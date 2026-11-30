#ifndef EPIC12_SPU_SPARSE_H
#define EPIC12_SPU_SPARSE_H
#include "epic12_spu_sparse_map.h"
#if EPIC12_SPU_SPARSE_BITMAP_ONLY
#include "epic12_spu_sparse_bitmap.h"
#endif

#define SPARSE_MAP_CAP 2048
#define SPARSE_DIRTY_CAP 1536
#define SPARSE_STAGE_BYTES (E12_SPU_SCRATCH - (SPARSE_MAP_CAP + SPARSE_DIRTY_CAP) * sizeof(struct sparse_span))

static unsigned sparse_line(const struct E12SpuJob *j, unsigned y, unsigned dest)
{
    unsigned row = dest ? j->reserved[1] + y :
        (j->reserved[0] + ((j->flags & E12_SPU_FLIPY) ? j->height - 1 - y : y)) & 4095;
    return (row_ea[row] + (dest ? j->dst_ea : j->src_ea)) >> 4;
}

static void sparse_transfer(unsigned char *data, const struct sparse_span *spans,
                            unsigned count, unsigned put)
{
    for (unsigned first = 0; first < count;) {
        unsigned n = count - first;
        if (n > E12_SPU_ROWS)
            n = E12_SPU_ROWS;
        for (unsigned i = 0; i < n; ++i) {
            src_list[i].notify = 0;
            src_list[i].size = spans[first+i].length * 16u;
            src_list[i].eal = spans[first+i].first * 16u;
        }
        unsigned char *local = data + spans[first].offset * 16u;
        if (put)
            mfc_putl(local, 0, src_list, n*sizeof(*src_list), 0, 0, 0);
        else
            mfc_getl(local, 0, src_list, n*sizeof(*src_list), 0, 0, 0);
        wait_tag(0);
        first += n;
    }
}

/* Returns zero to use the existing batch path. No VRAM writes on rejection. */
static unsigned execute_sparse(void)
{
#if EPIC12_SPU_SPARSE_BITMAP_ONLY
    unsigned snapshot = 0;
    struct bitmap_map *bitmap = (struct bitmap_map *)(scratch + E12_SPU_SCRATCH -
                                                      sizeof(struct bitmap_map));
    memset(bitmap, 0, sizeof(*bitmap));
#else
    unsigned collected = 0, snapshot = 0;
    struct sparse_span *raw = (struct sparse_span *)scratch;
    const unsigned raw_capacity = SPARSE_STAGE_BYTES / sizeof(*raw);
    struct sparse_span *map = (struct sparse_span *)(scratch + SPARSE_STAGE_BYTES);
    struct sparse_span *dirty = map + SPARSE_MAP_CAP;
#endif
    for (unsigned i = 0; i < batch.count; ++i) {
        const struct E12SpuJob *j = &batch_jobs[i];
        if (j->magic != E12_SPU_MAGIC || !j->width || !j->height ||
            ((j->src_ea | j->dst_ea | j->src_pitch | j->dst_pitch) & 15u) ||
            j->src_offset > 14 || j->dst_offset > 14 ||
            ((j->src_offset | j->dst_offset) & 1u) ||
            j->sa > 31 || j->da > 31 || j->tr > 63 || j->tg > 63 || j->tb > 63)
            return 0;
        unsigned ss = (j->src_offset + 2*j->width + 15) & ~15u;
        unsigned ds = (j->dst_offset + 2*j->width + 15) & ~15u;
        if (ss > 16384 || ds > 16384 || j->src_pitch < ss || j->dst_pitch < ds ||
            j->src_ea > 16384 - ss || j->dst_ea > 16384 - ds)
            return 0;
        unsigned need = (ss + ds) * j->height + E12_SPU_PREFIX + 32;
        if (need > snapshot)
            snapshot = need;
        if (snapshot >= SPARSE_STAGE_BYTES)
            return 0;
#if EPIC12_SPU_SPARSE_BITMAP_ONLY
        for (unsigned y = 0; y < j->height; ++y) {
            if (!bitmap_add(bitmap, sparse_line(j, y, 0), ss/16, 0) ||
                !bitmap_add(bitmap, sparse_line(j, y, 1), ds/16, 1))
                return 0;
        }
#else
        if (2u * j->height > raw_capacity - collected)
            return 0;
        for (unsigned y = 0; y < j->height; ++y) {
            raw[collected++] = (struct sparse_span){sparse_line(j, y, 0), ss/16, 0};
            raw[collected++] = (struct sparse_span){sparse_line(j, y, 1), ds/16, 0};
        }
#endif
    }
#if EPIC12_SPU_SPARSE_BITMAP_ONLY
    unsigned lines = bitmap_layout(bitmap);
    __asm__ __volatile__("" : : "r"(bitmap), "r"(lines) : "memory");
    return 0;
#else
    int count = sparse_sort_merge(raw, collected, map, SPARSE_MAP_CAP);
    if (count <= 0)
        return 0;
    collected = 0;
    for (unsigned i = 0; i < batch.count; ++i) {
        const struct E12SpuJob *j = &batch_jobs[i];
        unsigned ds = (j->dst_offset + 2*j->width + 15) & ~15u;
        for (unsigned y = 0; y < j->height; ++y)
            raw[collected++] = (struct sparse_span){sparse_line(j, y, 1), ds/16, 0};
    }
    int dirty_count = sparse_sort_merge(raw, collected, dirty, SPARSE_DIRTY_CAP);
    if (dirty_count <= 0)
        return 0;
    int lines = sparse_layout(map, count, (SPARSE_STAGE_BYTES - snapshot) / 16);
    if (!lines || !sparse_bind_dirty(map, count, dirty, dirty_count))
        return 0;
#if EPIC12_SPU_SPARSE_MAP_ONLY
    /* Keep the computed maps live in diagnostic builds. The original batch
     * path executes below, with no changes to external VRAM. */
    __asm__ __volatile__("" : : "r"(map), "r"(dirty), "r"(lines) : "memory");
    return 0;
#endif
    sparse_transfer(scratch, map, count, 0);
    for (unsigned i = 0; i < batch.count; ++i) {
        job = batch_jobs[i];
        unsigned ss = (job.src_offset + 2*job.width + 15) & ~15u;
        unsigned ds = (job.dst_offset + 2*job.width + 15) & ~15u;
        unsigned char *source = scratch + lines*16u + E12_SPU_PREFIX;
        unsigned char *dest = source + ss*job.height;
        for (unsigned y = 0; y < job.height; ++y) {
            int s = sparse_find(map, count, sparse_line(&job, y, 0), ss/16);
            int d = sparse_find(map, count, sparse_line(&job, y, 1), ds/16);
            if (s < 0 || d < 0)
                goto reject;
            memcpy(source+y*ss, scratch+s*16u, ss);
            memcpy(dest+y*ds, scratch+d*16u, ds);
        }
        job.scalar_pixels = job.vector_pixels = 0;
#if EPIC12_SPU_LUT
        set_luts();
#endif
        pixels(source, dest, ss, ds);
        for (unsigned y = 0; y < job.height; ++y) {
            int d = sparse_find(map, count, sparse_line(&job, y, 1), ds/16);
            memcpy(scratch+d*16u, dest+y*ds, ds);
        }
        batch.scalar_pixels += job.scalar_pixels;
        batch.vector_pixels += job.vector_pixels;
    }
    if (!sparse_compact_dirty(scratch, dirty, dirty_count, lines))
        goto reject;
    sparse_transfer(scratch, dirty, dirty_count, 1);
    batch.completed = batch.count;
    return 1;

reject:
    batch.scalar_pixels = batch.vector_pixels = 0;
    return 0;
#endif
}
#endif
