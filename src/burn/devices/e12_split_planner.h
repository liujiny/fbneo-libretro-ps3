/* Split-on-Hazard (RAW + WAR) segment planner and balanced N-band splitter
 * for EPIC12 multi-SPU batches. C++98 / GCC 4.1 compatible; zero SDK deps so
 * host unit tests verify the exact same code compiled for Cell PPU. */
#ifndef E12_SPLIT_PLANNER_H
#define E12_SPLIT_PLANNER_H

#include <stdint.h>

#ifndef E12_SPU_BATCH_CAP
#define E12_SPU_BATCH_CAP 304u
#endif

#ifndef E12_SPU_MAX_WORKERS
#define E12_SPU_MAX_WORKERS 6u
#endif

struct E12PlanSeg {
 uint16_t start;
 uint16_t end;
 uint16_t y0;
 uint16_t y1;
 uint8_t  multi;
 uint8_t  workers;
 uint16_t bands[E12_SPU_MAX_WORKERS + 1];
};

struct E12PlanStats {
 unsigned raw_splits;
 unsigned war_splits;
 unsigned id_y_saved;
 unsigned coalesced_singles;
};

static inline uint64_t e12_x_mask(unsigned x0_b, unsigned x1_b)
{
 const unsigned b0 = x0_b >> 8;
 const unsigned b1 = (x1_b - 1u) >> 8;
 if ((b1 - b0) >= 63u) return ~0ULL;
 return (((1ULL << (b1 - b0 + 1u)) - 1ULL) << b0);
}

static inline unsigned e12_plan_segments(
 const struct E12SpuJob *jobs,
 unsigned count,
 unsigned max_workers,
 struct E12PlanSeg *out_segs,
 struct E12PlanStats *stats)
{
 if (!count) return 0;
 if (max_workers > E12_SPU_MAX_WORKERS) max_workers = E12_SPU_MAX_WORKERS;

 if (max_workers <= 1u || count < 12u) {
  out_segs[0].start = 0;
  out_segs[0].end = (uint16_t)count;
  out_segs[0].y0 = 0;
  out_segs[0].y1 = 0;
  out_segs[0].multi = 0;
  out_segs[0].workers = 1;
  return 1;
 }

 uint16_t sx0[E12_SPU_BATCH_CAP], sx1[E12_SPU_BATCH_CAP];
 uint16_t dx0[E12_SPU_BATCH_CAP], dx1[E12_SPU_BATCH_CAP];
 uint16_t sy0[E12_SPU_BATCH_CAP], sy1[E12_SPU_BATCH_CAP], wrap_h[E12_SPU_BATCH_CAP];
 uint16_t dy0[E12_SPU_BATCH_CAP], dy1[E12_SPU_BATCH_CAP];
 uint64_t smask[E12_SPU_BATCH_CAP], dmask[E12_SPU_BATCH_CAP];
 uint8_t  id_y[E12_SPU_BATCH_CAP];

 for (unsigned i = 0; i < count; ++i) {
  const struct E12SpuJob &j = jobs[i];
  /* Pixel-exact byte intervals: Y-disjoint SPU bands never race on 16B RMW padding. */
  const unsigned sx_a = j.src_ea + j.src_offset, sx_b = sx_a + 2u * j.width;
  const unsigned dx_a = j.dst_ea + j.dst_offset, dx_b = dx_a + 2u * j.width;
  sx0[i] = (uint16_t)sx_a; sx1[i] = (uint16_t)sx_b;
  dx0[i] = (uint16_t)dx_a; dx1[i] = (uint16_t)dx_b;
  smask[i] = e12_x_mask(sx_a, sx_b);
  dmask[i] = e12_x_mask(dx_a, dx_b);

  const unsigned iy0 = j.reserved[1];
  const unsigned iy1 = iy0 + j.height;
  const unsigned isy0 = j.reserved[0];
  const unsigned first = (isy0 + j.height > 4096u) ? (4096u - isy0) : j.height;
  const unsigned isy1 = isy0 + first;
  const unsigned iwrap = (first < j.height) ? (j.height - first) : 0u;
  dy0[i] = (uint16_t)iy0; dy1[i] = (uint16_t)iy1;
  sy0[i] = (uint16_t)isy0; sy1[i] = (uint16_t)isy1; wrap_h[i] = (uint16_t)iwrap;
  id_y[i] = (((j.flags & E12_SPU_FLIPY) == 0u) && (isy0 == iy0) && (iwrap == 0u)) ? 1u : 0u;
 }

 /* Step 1: Greedy Split-on-Hazard (RAW + WAR).
  * Within any segment [seg_start, seg_end):
  *  - WAW is always preserved in-order per destination row by the single owner SPU.
  *  - Identity-Y RAW (i reads row y while writing row y, !flipy) is always same-band.
  *  - Identity-Y WAR (p read row y while writing row y, !flipy) is always same-band.
  *  - Any other RAW or WAR splits the segment right before job i. */
 struct E12RawSeg { uint16_t start, end, y0, y1; uint8_t multi; };
 E12RawSeg raw_segs[E12_SPU_BATCH_CAP];
 unsigned nraw = 0;

 unsigned seg_start = 0;
 uint64_t seg_dst_mask = 0;
 uint64_t seg_src_mask = 0;
 unsigned seg_y0 = 4096u;
 unsigned seg_y1 = 0u;

 for (unsigned i = 0; i < count; ++i) {
  int hazard = 0; /* 1=RAW, 2=WAR */
  if (i > seg_start) {
   /* RAW: job i reads from a region written by an earlier job p in [seg_start, i). */
   if (seg_dst_mask & smask[i]) {
    if (id_y[i]) {
     if (stats) ++stats->id_y_saved;
    } else {
     const unsigned isx0 = sx0[i], isx1 = sx1[i];
     const unsigned isy0 = sy0[i], isy1 = sy1[i], iwrap = wrap_h[i];
     for (unsigned p = seg_start; p < i; ++p) {
      if (isx0 < dx1[p] && isx1 > dx0[p]) {
       if ((isy0 < dy1[p] && isy1 > dy0[p]) || (iwrap && dy0[p] < iwrap)) {
        hazard = 1;
        break;
       }
      }
     }
    }
   }
   /* WAR: job i writes to a region read by an earlier job p in [seg_start, i).
    * When stats == NULL, identity-Y readers never populate seg_src_mask and are
    * skipped immediately, avoiding O(n) scans when only identity-Y jobs precede i. */
   if (!hazard && (seg_src_mask & dmask[i])) {
    const unsigned idx0 = dx0[i], idx1 = dx1[i];
    const unsigned idy0 = dy0[i], idy1 = dy1[i];
    for (unsigned p = seg_start; p < i; ++p) {
     if (!stats && id_y[p]) continue;
     if (idx0 < sx1[p] && idx1 > sx0[p]) {
      if ((idy0 < sy1[p] && idy1 > sy0[p]) || (wrap_h[p] && idy0 < wrap_h[p])) {
       if (id_y[p]) {
        ++stats->id_y_saved;
       } else {
        hazard = 2;
        break;
       }
      }
     }
    }
   }
  }

  if (hazard) {
   if (stats) {
    if (hazard == 1) ++stats->raw_splits;
    else ++stats->war_splits;
   }
   const unsigned seg_len = i - seg_start;
   const unsigned seg_h = (seg_y1 >= seg_y0) ? (seg_y1 - seg_y0 + 1u) : 0u;
   raw_segs[nraw].start = (uint16_t)seg_start;
   raw_segs[nraw].end   = (uint16_t)i;
   raw_segs[nraw].y0    = (uint16_t)seg_y0;
   raw_segs[nraw].y1    = (uint16_t)seg_y1;
   raw_segs[nraw].multi = (seg_len >= 12u && seg_h >= 12u) ? 1u : 0u;
   ++nraw;
   seg_start = i;
   seg_dst_mask = 0;
   seg_src_mask = 0;
   seg_y0 = 4096u;
   seg_y1 = 0u;
  }

  seg_dst_mask |= dmask[i];
  if (stats || !id_y[i]) seg_src_mask |= smask[i];
  if (dy0[i] < seg_y0) seg_y0 = dy0[i];
  if ((unsigned)(dy1[i] - 1u) > seg_y1) seg_y1 = dy1[i] - 1u;
 }

 /* Close trailing segment */
 {
  const unsigned seg_len = count - seg_start;
  const unsigned seg_h = (seg_y1 >= seg_y0) ? (seg_y1 - seg_y0 + 1u) : 0u;
  raw_segs[nraw].start = (uint16_t)seg_start;
  raw_segs[nraw].end   = (uint16_t)count;
  raw_segs[nraw].y0    = (uint16_t)seg_y0;
  raw_segs[nraw].y1    = (uint16_t)seg_y1;
  raw_segs[nraw].multi = (seg_len >= 12u && seg_h >= 12u) ? 1u : 0u;
  ++nraw;
 }

 /* Step 2: Coalesce adjacent single-SPU segments so chains of tiny hazards
  * pay only one single-SPU SNR/event roundtrip instead of many. */
 unsigned nout = 0;
 for (unsigned s = 0; s < nraw; ++s) {
  if (!raw_segs[s].multi && nout > 0 && !out_segs[nout - 1].multi) {
   out_segs[nout - 1].end = raw_segs[s].end;
   if (stats) ++stats->coalesced_singles;
   continue;
  }
  E12PlanSeg &dst = out_segs[nout++];
  dst.start = raw_segs[s].start;
  dst.end   = raw_segs[s].end;
  dst.y0    = raw_segs[s].y0;
  dst.y1    = raw_segs[s].y1;
  dst.multi = raw_segs[s].multi;
  dst.workers = 1;

  /* Step 3: Compute balanced N-way Y bands for multi-SPU segments. */
  if (dst.multi) {
   const unsigned seg_h = (unsigned)dst.y1 - (unsigned)dst.y0 + 1u;
   unsigned w_use = max_workers;
   if (seg_h < w_use * 3u) w_use = seg_h / 3u;
   if (w_use < 2u) {
    dst.multi = 0;
    /* Re-check coalescing with previous single segment if downgraded */
    if (nout >= 2 && !out_segs[nout - 2].multi) {
     out_segs[nout - 2].end = dst.end;
     --nout;
     if (stats) ++stats->coalesced_singles;
    }
    continue;
   }

   unsigned row_buckets[32];
   for (unsigned b = 0; b < 32u; ++b) row_buckets[b] = 0u;
   unsigned total_work = 0u;
   const unsigned ry0 = dst.y0;
   const uint32_t inv_h = (32u << 16) / seg_h;
   for (unsigned i = dst.start; i < dst.end; ++i) {
    const unsigned jy0 = dy0[i], jy1 = dy1[i];
    unsigned b0 = (unsigned)(((jy0 - ry0) * inv_h) >> 16);
    unsigned b1 = (unsigned)(((jy1 - 1u - ry0) * inv_h) >> 16);
    if (b0 > 31u) b0 = 31u;
    if (b1 > 31u) b1 = 31u;
    const unsigned w = jobs[i].width;
    for (unsigned b = b0; b <= b1; ++b) row_buckets[b] += w;
    total_work += w * (b1 - b0 + 1u);
   }

   if (total_work == 0u) {
    dst.multi = 0;
    if (nout >= 2 && !out_segs[nout - 2].multi) {
     out_segs[nout - 2].end = dst.end;
     --nout;
     if (stats) ++stats->coalesced_singles;
    }
    continue;
   }

   dst.workers = (uint8_t)w_use;
   dst.bands[0] = (uint16_t)ry0;
   dst.bands[w_use] = (uint16_t)(dst.y1 + 1u);

   unsigned acc = 0u;
   unsigned cur_k = 1u;
   unsigned target = (total_work * cur_k) / w_use;
   for (unsigned b = 0; b < 32u && cur_k < w_use; ++b) {
    acc += row_buckets[b];
    const unsigned by = ry0 + ((b + 1u) * seg_h) / 32u;
    while (cur_k < w_use && acc >= target) {
     unsigned min_y = (unsigned)dst.bands[cur_k - 1u] + 1u;
     unsigned max_y = (unsigned)(dst.y1 + 1u) - (w_use - cur_k);
     unsigned clamped = by;
     if (clamped < min_y) clamped = min_y;
     if (clamped > max_y) clamped = max_y;
     dst.bands[cur_k] = (uint16_t)clamped;
     ++cur_k;
     target = (total_work * cur_k) / w_use;
    }
   }
   while (cur_k < w_use) {
    unsigned fallback = ry0 + (seg_h * cur_k) / w_use;
    unsigned min_y = (unsigned)dst.bands[cur_k - 1u] + 1u;
    unsigned max_y = (unsigned)(dst.y1 + 1u) - (w_use - cur_k);
    if (fallback < min_y) fallback = min_y;
    if (fallback > max_y) fallback = max_y;
    dst.bands[cur_k] = (uint16_t)fallback;
    ++cur_k;
   }
  }
 }

 return nout;
}

#endif /* E12_SPLIT_PLANNER_H */
