// license:BSD-3-Clause
// copyright-holders:David Haywood, Luca Elia
/* Serial Flash Device */

#include "burnint.h"
#include "serflash.h"
#if defined(__PS3__) && defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
#if defined(__PSL1GHT__)
#include <sys/file.h>
#include <lv2/sysfs.h>
static inline int serflash_native_open(const char *path, int *out_fd)
{
	s32 fd = -1;
	s32 rc = sysLv2FsOpen(path, SYS_O_RDONLY, &fd, 0, NULL, 0);
	*out_fd = (rc == 0) ? (int)fd : -1;
	return (int)rc;
}
static inline void serflash_native_close(int fd)
{
	if (fd >= 0) sysLv2FsClose(fd);
}
static inline bool serflash_native_read_at(int fd, uint64_t offset, void *dst, uint64_t bytes)
{
	u64 pos = 0, got = 0;
	if (sysLv2FsLSeek64(fd, offset, SEEK_SET, &pos) != 0) return false;
	return sysLv2FsRead(fd, dst, bytes, &got) == 0 && got == bytes;
}
#else
#include <cell/fs/cell_fs_file_api.h>
#include <cell/fs/cell_fs_errno.h>
static inline int serflash_native_open(const char *path, int *out_fd)
{
	int fd = -1;
	int rc = cellFsOpen(path, CELL_FS_O_RDONLY, &fd, NULL, 0);
	*out_fd = (rc == CELL_FS_SUCCEEDED) ? fd : -1;
	return rc;
}
static inline void serflash_native_close(int fd)
{
	if (fd >= 0) cellFsClose(fd);
}
static inline bool serflash_native_read_at(int fd, uint64_t offset, void *dst, uint64_t bytes)
{
	uint64_t got = 0;
	return cellFsReadWithOffset(fd, offset, dst, bytes, &got) == CELL_FS_SUCCEEDED && got == bytes;
}
#endif
#endif
#ifdef __PS3__
#include "ps3_memory_pool.h"
#if defined(PS3_FLASH_TRACE) && PS3_FLASH_TRACE
#include "ps3_benchmark.h"
/* Bounded diagnostic capture. No clocks or file writes in the read hot path. */
struct ps3_flash_trace_row { unsigned frame, row, event; };
static ps3_flash_trace_row ps3_flash_trace[16384];
static unsigned ps3_flash_trace_count, ps3_flash_trace_dropped;
static void ps3_flash_trace_note(unsigned row, unsigned event)
{
	if (!g_ps3_bench.active) return;
	if (ps3_flash_trace_count == 16384) { ++ps3_flash_trace_dropped; return; }
	ps3_flash_trace_row &r = ps3_flash_trace[ps3_flash_trace_count++];
	r.frame = g_ps3_bench.current_frame;
	r.row = row;
	r.event = event; /* 0=read miss, 1=read hit, 2=write */
}
void ps3_flash_trace_dump()
{
	FILE *f = fopen("/dev_hdd0/tmp/fbneo_flash_trace.csv", "w");
	if (!f) return;
	fprintf(f, "frame,row,event\n");
	for (unsigned i=0; i<ps3_flash_trace_count; ++i) {
		const ps3_flash_trace_row &r=ps3_flash_trace[i];
		fprintf(f, "%u,%u,%u\n", r.frame, r.row, r.event);
	}
	fprintf(f, "dropped,%u,0\n", ps3_flash_trace_dropped);
	fclose(f);
}
#endif
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
#include "ps3_benchmark.h"
#if defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
extern "C" unsigned long long ps3_bench_diagnostic_now_us();
struct ps3_flash_io_row {
	unsigned frame, page;
	unsigned long long seek_us, read_us;
};
static ps3_flash_io_row ps3_flash_io_rows[32768];
static unsigned ps3_flash_io_count, ps3_flash_io_dropped;

#ifdef __PS3__
static uint32_t s_mmpork_page_bitmap[2048]; // 65536 bits

static void mmpork_flash_track_access(uint32_t row)
{
	if (row < 65536) {
		s_mmpork_page_bitmap[row >> 5] |= (1u << (row & 31));
	}
}

extern "C" void mmpork_flash_dump_ranges()
{
	FILE *f = fopen("/dev_hdd0/tmp/mmpork_flash_ranges.txt", "w");
	if (!f) return;
	unsigned total_pages = 0;
	unsigned range_count = 0;
	int range_start = -1;
	for (unsigned i = 0; i < 65536; ++i) {
		bool accessed = (s_mmpork_page_bitmap[i >> 5] & (1u << (i & 31))) != 0;
		if (accessed) {
			if (range_start < 0) range_start = (int)i;
		} else {
			if (range_start >= 0) {
				unsigned len = i - (unsigned)range_start;
				fprintf(f, "    {%u, %u},\n", (unsigned)range_start, len);
				total_pages += len;
				range_count++;
				range_start = -1;
			}
		}
	}
	if (range_start >= 0) {
		unsigned len = 65536 - (unsigned)range_start;
		fprintf(f, "    {%u, %u},\n", (unsigned)range_start, len);
		total_pages += len;
		range_count++;
	}
	fprintf(f, "// total_ranges=%u total_pages=%u total_bytes=%u\n", range_count, total_pages, total_pages * 2112);
	fclose(f);
}
#endif

void ps3_flash_io_dump()
{
#if defined(__PS3__) && defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
	mmpork_flash_dump_ranges();
#endif
	FILE *f=fopen("/dev_hdd0/tmp/fbneo_flash_io.csv","w");
	if (!f) return;
	fprintf(f,"frame,page,seek_us,read_us\n");
	for (unsigned i=0;i<ps3_flash_io_count;++i) {
		const ps3_flash_io_row &r=ps3_flash_io_rows[i];
		fprintf(f,"%u,%u,%llu,%llu\n",r.frame,r.page,r.seek_us,r.read_us);
	}
	fprintf(f,"dropped,%u,0,0\n",ps3_flash_io_dropped);
	fclose(f);
}
#endif
/* Nested within SH-3 phase 0: time only real backing-file reads, not hits. */
struct ps3_flash_io_scope {
#if defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
	unsigned page;
	unsigned long long start, positioned;
#endif
	ps3_flash_io_scope(unsigned row) {
		ps3_bench_phase_begin(5);
#if defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
		page=row; start=positioned=ps3_bench_diagnostic_now_us();
#endif
	}
	void seek_done() {
#if defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
		positioned=ps3_bench_diagnostic_now_us();
#endif
	}
	~ps3_flash_io_scope() {
#if defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
		const unsigned long long end=ps3_bench_diagnostic_now_us();
		if (g_ps3_bench.active && g_ps3_bench.current_frame >= 2) {
			if (ps3_flash_io_count < sizeof(ps3_flash_io_rows) / sizeof(ps3_flash_io_rows[0])) {
				ps3_flash_io_row &r=ps3_flash_io_rows[ps3_flash_io_count++];
				r.frame=g_ps3_bench.current_frame;r.page=page;
				r.seek_us=positioned-start;r.read_us=end-positioned;
			} else ++ps3_flash_io_dropped;
		}
#endif
		ps3_bench_phase_end(5);
	}
};
#endif
#endif


// runtime state
enum { IDLE = 0, READ, READ_ID, READ_STATUS, BLOCK_ERASE, PAGE_PROGRAM };

static INT32  m_length;
static UINT8* m_region;
static UINT16 m_flash_page_size;
#ifdef __PS3__
static FILE *m_region_file;
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
static int m_region_native_fd = -1;
#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
#include "cv1k_flash_ahead.h"
#endif
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
#include "cv1k_flash_rsx_cache.h"
#endif
#if defined(CV1K_FLASH_NATIVE_VERIFY) && CV1K_FLASH_NATIVE_VERIFY
#include "cv1k_flash_native_verify.h"
#endif
#endif

#define CV1K_CACHE_WAYS 2
#ifndef CV1K_CACHE_SETS
#define CV1K_CACHE_SETS 256
#endif
#if CV1K_CACHE_SETS < 1 || (CV1K_CACHE_SETS & (CV1K_CACHE_SETS - 1))
#error CV1K_CACHE_SETS must be a power of two
#endif
#define CV1K_CACHE_TOTAL (CV1K_CACHE_SETS * CV1K_CACHE_WAYS)

static UINT8 *cv1k_cache_data = NULL;
static UINT32 cv1k_cache_tags[CV1K_CACHE_TOTAL];
static UINT8  cv1k_cache_lru[CV1K_CACHE_SETS];

static void cv1k_cache_init()
{
	if (!cv1k_cache_data) {
		cv1k_cache_data = (UINT8*)BurnMalloc(CV1K_CACHE_TOTAL * m_flash_page_size);
	}
	if (cv1k_cache_data) {
		memset(cv1k_cache_tags, 0xFF, sizeof(cv1k_cache_tags));
		memset(cv1k_cache_lru, 0, sizeof(cv1k_cache_lru));
	}
}

static void cv1k_cache_free()
{
	if (cv1k_cache_data) {
		BurnFree(cv1k_cache_data);
		cv1k_cache_data = NULL;
	}
}

#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
// ddpdfk cold boot: starts of measured slow NAND bursts before stage 1.
// Load their initial windows from the open file before starting the worker.
struct DdpfkFlashEntryRange {
    unsigned first, pages;
};
static const DdpfkFlashEntryRange ddpdfk_flash_entry_ranges[] = {
    {889, 128}, {2192, 128}, {3806, 560}, {7177, 485}, {8140, 128},
    {9142, 64}, {9763, 64},
    {12804, 64}, {18452, 64}, {18763, 64}, {22921, 64}, {26211, 64},
    {33597, 128}, {33970, 128}, {35460, 64},
    {39308, 128}, {39494, 256}, {41480, 144}, {42163, 128},
    {42598, 64}, {43405, 64}, {44274, 64},
    {47005, 64}, {53025, 64}
};
#ifdef MMPORK_FLASH_PREWARM
static const DdpfkFlashEntryRange mmpork_flash_entry_ranges[] = {
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {722, 29},
#endif
    {1198, 32}, {1283, 32},
#ifdef MMPORK_FLASH_PREWARM_BURSTS
    {1616, 280}, {2574, 317},
#else
    {2574, 32},
#endif
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {4158, 11}, {4856, 47},
#endif
    {5900, 16},
#ifdef MMPORK_FLASH_PREWARM_ROLE3
    {5997, 17}, {6062, 25},
#endif
    {6087, 16},
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {6301, 129},
#endif
    {6430, 8},
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {6576, 17},
#else
    {6577, 16},
#endif
    {6873, 2}, {7880, 16}, {8133, 16},
#ifdef MMPORK_FLASH_PREWARM_ROLE3
    {8163, 75}, {9030, 134},
#endif
    {9427, 8},
#ifdef MMPORK_FLASH_PREWARM_ROLE3
    {10014, 178},
#endif
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {12686, 284},
#endif
#ifdef MMPORK_FLASH_PREWARM_ROLE3
    {13024, 84},
#endif
#ifdef MMPORK_FLASH_PREWARM_BURSTS
    {17585, 59}, {17795, 16}, {17813, 61},
#else
    {17795, 16}, {17813, 8},
#endif
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {19470, 24}, {20362, 32}, {20955, 5}, {20965, 4}, {21098, 24},
#endif
    {22921, 2}, {22954, 2}, {22988, 2}, {23021, 2}, {23088, 2},
    {23144, 2}, {23224, 16}, {23373, 2},
    {23771, 2}, {23813, 2}, {23872, 16}, {23919, 6},
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {24004, 6},
#endif
#ifdef MMPORK_FLASH_PREWARM_BURSTS
#ifdef MMPORK_FLASH_PREWARM_ROLE1
    {29815, 200}, {30293, 74},
#ifdef MMPORK_FLASH_PREWARM_ROLE3
    {30367, 37}, {30564, 70},
#endif
    {31859, 59}
#else
    {29815, 16}, {29923, 92}, {31859, 59}
#endif
#else
    {29815, 16}, {31859, 8}
#endif
};
#endif
#ifdef IBARA_FLASH_PREWARM
static const DdpfkFlashEntryRange ibara_flash_entry_ranges[] = {
    {0, 64}, {128, 63}, {252, 471}, {748, 126}
};
#endif
static const DdpfkFlashEntryRange *flash_entry_ranges;
static unsigned flash_entry_count;
static UINT8 *ddpdfk_flash_entry_cache;
static unsigned ddpdfk_flash_entry_hits;

static void ddpdfk_flash_entry_free()
{
    if (ddpdfk_flash_entry_cache)
        BurnFree(ddpdfk_flash_entry_cache);
    ddpdfk_flash_entry_cache = NULL;
}

static void ddpdfk_flash_entry_init()
{
    const char *name = BurnDrvGetTextA(DRV_NAME);
    if (!name || m_region_native_fd < 0 || m_length != 0x8400000 ||
            m_flash_page_size != 2112)
        return;

    if (strcmp(name, "ddpdfk") == 0) {
        flash_entry_ranges = ddpdfk_flash_entry_ranges;
        flash_entry_count = sizeof(ddpdfk_flash_entry_ranges) / sizeof(ddpdfk_flash_entry_ranges[0]);
#ifdef MMPORK_FLASH_PREWARM
    } else if (strcmp(name, "mmpork") == 0) {
        flash_entry_ranges = mmpork_flash_entry_ranges;
        flash_entry_count = sizeof(mmpork_flash_entry_ranges) / sizeof(mmpork_flash_entry_ranges[0]);
#endif
#ifdef IBARA_FLASH_PREWARM
    } else if (strcmp(name, "ibara") == 0 || strcmp(name, "ibarao") == 0) {
        flash_entry_ranges = ibara_flash_entry_ranges;
        flash_entry_count = sizeof(ibara_flash_entry_ranges) / sizeof(ibara_flash_entry_ranges[0]);
#endif
    } else {
        return;
    }

    unsigned pages = 0;
    for (unsigned i = 0; i < flash_entry_count; ++i)
        pages += flash_entry_ranges[i].pages;
    ddpdfk_flash_entry_cache = (UINT8 *)BurnMalloc(pages * m_flash_page_size);
    if (!ddpdfk_flash_entry_cache)
        return;

    ddpdfk_flash_entry_hits = 0;
    unsigned offset = 0;
    for (unsigned i = 0; i < flash_entry_count; ++i) {
        const DdpfkFlashEntryRange &range = flash_entry_ranges[i];
        const unsigned bytes = range.pages * m_flash_page_size;
        if (!serflash_native_read_at(m_region_native_fd, (uint64_t)range.first * m_flash_page_size,
                ddpdfk_flash_entry_cache + offset, bytes)) {
            ddpdfk_flash_entry_free();
            return;
        }
        offset += bytes;
    }
    ps3_mem_diag_print("[SERFLASH ENTRY] cached pages=%u bytes=%u\n", pages, offset);
}

static bool ddpdfk_flash_entry_read(UINT32 row, UINT8 *dst, INT32 len)
{
    if (!ddpdfk_flash_entry_cache || len <= 0 || (unsigned)len > m_flash_page_size)
        return false;
    unsigned position = 0;
    for (unsigned i = 0; i < flash_entry_count; ++i) {
        const DdpfkFlashEntryRange &range = flash_entry_ranges[i];
        const unsigned offset = row - range.first;
        if (offset < range.pages) {
            memcpy(dst, ddpdfk_flash_entry_cache + (position + offset) * m_flash_page_size, len);
            ++ddpdfk_flash_entry_hits;
#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
            if (offset == 0 || offset + 32 >= range.pages) {
                cv1k_flash_ahead.poll(false);
                if (cv1k_flash_ahead.policy.pending < 0)
                    cv1k_flash_ahead.on_demand_miss_serviced(range.first + range.pages - 1);
            }
#endif
            return true;
        }
        position += range.pages;
    }
    return false;
}
#endif

#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
static inline void ddpdfk_flash_check_hint(UINT32 page)
{
    switch (page) {
        case 47129: cv1k_flash_ahead.hint(48432); break;
        case 48556: cv1k_flash_ahead.hint(50046); break;
        case 50170: cv1k_flash_ahead.hint(51908); break;
        case 7827:  cv1k_flash_ahead.hint(7980);  break;
        default: break;
    }
}
#endif

static INT32 flash_page_read(UINT32 row, UINT8 *dst, INT32 len)
{
#if defined(__PS3__) && defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
	mmpork_flash_track_access(row);
#endif
#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
	ddpdfk_flash_check_hint(row);
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
    if (ddpdfk_flash_entry_read(row, dst, len)) return 0;
#endif
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
	flash_rsx_prepare(m_region_native_fd,(unsigned)m_length);
#endif
	if (m_region_file) {
#if defined(PS3_FLASH_TRACE) && PS3_FLASH_TRACE
		const unsigned ti = (row & (CV1K_CACHE_SETS - 1)) * 2;
		ps3_flash_trace_note(row, cv1k_cache_data &&
			(cv1k_cache_tags[ti] == row || cv1k_cache_tags[ti+1] == row));
#endif
		if (cv1k_cache_data) {
#if !PS3_QUIET_FRAME_LOGS
			// The diagnostic flushes to disk, including on the first cache access.
			static UINT32 s_flash_reads = 0;
			static UINT32 s_flash_misses = 0;
			s_flash_reads++;
			if (s_flash_reads <= 10 || s_flash_reads % 500 == 0) {
				ps3_mem_diag_print("[SERFLASH] reads=%u misses=%u last_row=%u\n", s_flash_reads, s_flash_misses, row);
			}
#endif
			UINT32 set = row & (CV1K_CACHE_SETS - 1);
			UINT32 idx0 = (set << 1);
			UINT32 idx1 = idx0 + 1;

			if (cv1k_cache_tags[idx0] == row) {
				cv1k_cache_lru[set] = 1;
				memcpy(dst, cv1k_cache_data + (idx0 * m_flash_page_size), len);
				return 0;
			}
			if (cv1k_cache_tags[idx1] == row) {
				cv1k_cache_lru[set] = 0;
				memcpy(dst, cv1k_cache_data + (idx1 * m_flash_page_size), len);
				return 0;
			}

#if !PS3_QUIET_FRAME_LOGS
			s_flash_misses++;
#endif
			UINT32 victim_idx = cv1k_cache_lru[set] ? idx1 : idx0;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
			ps3_flash_io_scope io(row);
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
			if (cv1k_flash_ahead.read(row,cv1k_cache_data+victim_idx*m_flash_page_size,m_flash_page_size)) {
			} else
#endif
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
			if (flash_rsx_read((uint64_t)row*m_flash_page_size,cv1k_cache_data+victim_idx*m_flash_page_size,m_flash_page_size)) {
			} else
#endif
			if (m_region_native_fd >= 0) {
				if (!serflash_native_read_at(m_region_native_fd,
					(uint64_t)row*m_flash_page_size,
					cv1k_cache_data+victim_idx*m_flash_page_size,
					m_flash_page_size)) {
					ps3_mem_diag_print("[SERFLASH ERROR] positioned read failed row=%u\n",row);
					return 1;
				}
#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
				cv1k_flash_ahead.on_demand_miss_serviced(row);
#endif
			} else {
#endif
			if (fseek(m_region_file, (long)(row * m_flash_page_size), SEEK_SET)) {
				ps3_mem_diag_print("[SERFLASH ERROR] fseek failed row=%u\n", row);
				return 1;
			}
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
			io.seek_done();
#endif
			if (fread(cv1k_cache_data + (victim_idx * m_flash_page_size), 1, m_flash_page_size, m_region_file) != m_flash_page_size) {
				ps3_mem_diag_print("[SERFLASH ERROR] fread failed row=%u\n", row);
				return 1;
			}
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
			}
#endif

			cv1k_cache_tags[victim_idx] = row;
			cv1k_cache_lru[set] = (victim_idx == idx0) ? 1 : 0;
			memcpy(dst, cv1k_cache_data + (victim_idx * m_flash_page_size), len);
			return 0;
		}

#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
		ps3_flash_io_scope io(row);
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
		if (cv1k_flash_ahead.read(row,dst,len)) return 0;
#endif
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
		if (flash_rsx_read((uint64_t)row*m_flash_page_size,dst,len)) return 0;
#endif
		if (m_region_native_fd >= 0) {
			int rc = serflash_native_read_at(m_region_native_fd,
				(uint64_t)row*m_flash_page_size,dst,(uint64_t)len) ? 0 : 1;
#if defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
			if (rc == 0) cv1k_flash_ahead.on_demand_miss_serviced(row);
#endif
			return rc;
		}
#endif
		if (fseek(m_region_file, (long)(row * m_flash_page_size), SEEK_SET)) return 1;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
		io.seek_done();
#endif
		return fread(dst, 1, len, m_region_file) == (size_t)len ? 0 : 1;
	}
	memcpy(dst, m_region + row * m_flash_page_size, len);
	return 0;
}

#ifdef __PS3__
void serflash_rsx_warmup()
{
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
	flash_rsx_prepare(m_region_native_fd,(unsigned)m_length);
#endif
}
#endif

static void flash_page_write(UINT32 row, const UINT8 *src, INT32 len)
{
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
    ddpdfk_flash_entry_free();
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ && defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
	/* Join before any write: never expose prefetched pre-write bytes. Disable
	 * speculation for the rest of this session; ordinary cache/write rules stay. */
	cv1k_flash_ahead.stop();
#endif
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
	flash_rsx_mark_dirty(row); /* Invalidate only the written page; keep read-only ROM mirror alive. */
#endif
	if (m_region_file) {
#if defined(PS3_FLASH_TRACE) && PS3_FLASH_TRACE
		ps3_flash_trace_note(row, 2);
#endif
		if (cv1k_cache_data) {
			UINT32 set = row & (CV1K_CACHE_SETS - 1);
			UINT32 idx0 = (set << 1);
			UINT32 idx1 = idx0 + 1;
			if (cv1k_cache_tags[idx0] == row) {
				memcpy(cv1k_cache_data + (idx0 * m_flash_page_size), src, len);
			} else if (cv1k_cache_tags[idx1] == row) {
				memcpy(cv1k_cache_data + (idx1 * m_flash_page_size), src, len);
			}
		}
		if (!fseek(m_region_file, (long)(row * m_flash_page_size), SEEK_SET)) {
			fwrite(src, 1, len, m_region_file);
			fflush(m_region_file);
		}
	} else memcpy(m_region + row * m_flash_page_size, src, len);
}
#endif

static UINT32 m_row_num;

static UINT8 m_flash_state;

static UINT8 m_flash_enab;

static UINT8 m_flash_cmd_seq;
static UINT32 m_flash_cmd_prev;

static UINT8 m_flash_addr_seq;
static UINT8 m_flash_read_seq;

static UINT32 m_flash_row;
static UINT16 m_flash_col;
static int m_flash_page_addr;
static UINT32 m_flash_page_index;

static UINT8 *m_flashwritemap;

static UINT8 m_last_flash_cmd;

static UINT32 m_flash_addr;

static UINT8 *m_flash_page_data;

static void flash_change_state(UINT8 state); // forward

//-------------------------------------------------
//  device_start - device-specific startup
//-------------------------------------------------
void serflash_nvram_read();
void serflash_nvram_write();

void serflash_scan(INT32 nAction, INT32 *pnMin)
{
	if (nAction & ACB_DRIVER_DATA) {
		SCAN_VAR(m_flash_state);
		SCAN_VAR(m_flash_enab);
		SCAN_VAR(m_flash_cmd_seq);
		SCAN_VAR(m_flash_cmd_prev);
		SCAN_VAR(m_flash_addr_seq);
		SCAN_VAR(m_flash_read_seq);
		SCAN_VAR(m_flash_row);
		SCAN_VAR(m_flash_col);
		SCAN_VAR(m_flash_page_addr);
		SCAN_VAR(m_flash_page_index);

		ScanVar(m_flashwritemap, m_row_num, "FlashWriteMap");

		SCAN_VAR(m_last_flash_cmd);

		SCAN_VAR(m_flash_addr);

		ScanVar(m_flash_page_data, m_flash_page_size, "FlashPageData");
	}

	if (nAction & ACB_NVRAM) {
		if (nAction & ACB_READ) { // read from game -> write to state
			serflash_nvram_write();
		}
		if (nAction & ACB_WRITE) { // write to game <- read from state
			serflash_nvram_read();
		}
	}
}

void serflash_init(UINT8 *rom, INT32 length)
{
	m_length = length;
	m_region = rom;

	m_flash_page_size = 2048+64;
	m_row_num = m_length / m_flash_page_size;

	m_flashwritemap = (UINT8*)BurnMalloc(m_row_num);
	memset(m_flashwritemap, 0, m_row_num);

	m_flash_page_data = (UINT8*)BurnMalloc(m_flash_page_size);
	memset(m_flash_page_data, 0, m_flash_page_size);
}
#ifdef __PS3__
INT32 serflash_init_file(const char *path, INT32 length)
{
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
    ddpdfk_flash_entry_free();
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ && defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
	cv1k_flash_ahead.stop();
#endif
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
	flash_rsx_release();flash_rsx_attempted=false;flash_rsx_reads=0;
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ && defined(CV1K_FLASH_NATIVE_VERIFY) && CV1K_FLASH_NATIVE_VERIFY
	const bool native_verified=cv1k_flash_native_verify();
	ps3_mem_diag_print("[SERFLASH VERIFY] VFS/CellFS coherence, cursor, short-read, cleanup: %s\n",native_verified?"PASS":"FAIL");
	if(!native_verified)return 1;
#endif
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS && defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
	ps3_flash_io_count=ps3_flash_io_dropped=0;
#endif
#if defined(PS3_FLASH_TRACE) && PS3_FLASH_TRACE
	ps3_flash_trace_count = ps3_flash_trace_dropped = 0;
#endif
	const char mode[] = {'r','+','b',0};
	m_region_file = fopen(path, mode);
#if 0
	m_region_file = fopen(path, "r+b");
	if (!m_region_file) return 1;
#endif
	if (!m_region_file) return 1;
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
	/* Only the already-extracted local flash image bypasses RetroArch VFS.
	 * VFS remains the owner of writes; flash_page_write flushes before any
	 * later native read. A separate positioned-read fd has no buffered data
	 * or shared seek position. If opening fails, retain the original path. */
	m_region_native_fd=-1;
	const int native_rc=serflash_native_open(path,&m_region_native_fd);
	ps3_mem_diag_print("[SERFLASH] native positioned reader fd=%d rc=%d\n",m_region_native_fd,native_rc);
#endif
	serflash_init(NULL, length);
	cv1k_cache_init();
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
#if !(defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE)
    ddpdfk_flash_entry_init();
#endif
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ && defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
	if(m_region_native_fd>=0)cv1k_flash_ahead.start(path,(unsigned)length,m_flash_page_size);
#endif
	return 0;
}
#endif

void serflash_exit()
{
#if defined(__PS3__) && defined(PS3_FLASH_IO_PROFILE) && PS3_FLASH_IO_PROFILE
	mmpork_flash_dump_ranges();
#endif
#if defined(__PS3__) && defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ && defined(CV1K_FLASH_ASYNC_AHEAD) && CV1K_FLASH_ASYNC_AHEAD
	cv1k_flash_ahead.stop();
#endif
	BurnFree(m_flashwritemap);
	BurnFree(m_flash_page_data);
#ifdef __PS3__
	cv1k_cache_free();
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
    if (ddpdfk_flash_entry_cache)
        ps3_mem_diag_print("[SERFLASH ENTRY] cache_hits=%u\n", ddpdfk_flash_entry_hits);
    ddpdfk_flash_entry_free();
#endif
#if defined(CV1K_FLASH_NATIVE_READ) && CV1K_FLASH_NATIVE_READ
#if defined(CV1K_FLASH_RSX_CACHE) && CV1K_FLASH_RSX_CACHE
	flash_rsx_release();
#endif
	if (m_region_native_fd >= 0) serflash_native_close(m_region_native_fd);
	m_region_native_fd=-1;
#endif
	if (m_region_file) fclose(m_region_file);
	m_region_file = NULL;
#endif
}

static void serflash_hard_reset()
{
//  logerror("%08x FLASH: RESET\n", cpuexec_describe_context(machine));

	m_flash_state = READ;

	m_flash_cmd_prev = -1;
	m_flash_cmd_seq = 0;

	m_flash_addr_seq = 0;
	m_flash_read_seq = 0;

	m_flash_row = 0;
	m_flash_col = 0;

	memset(m_flash_page_data, 0, m_flash_page_size);
	m_flash_page_addr = 0;
	m_flash_page_index = 0;
}

void serflash_reset()
{
	m_flash_enab = 0;
	serflash_hard_reset();

	m_last_flash_cmd = 0x00;
	m_flash_addr_seq = 0;
	m_flash_addr = 0;

	m_flash_page_addr = 0;
}


//-------------------------------------------------
//  nvram_read - called to read SERFLASH from the
//  .nv file
//-------------------------------------------------

#define END_MARKER 0x12345678

void serflash_nvram_read()
{
#ifdef __PS3__
	if (m_region_file) return;
#endif
	if (m_length % m_flash_page_size) return; // region size must be multiple of flash page size
	int size = m_length / m_flash_page_size;

	{
		UINT32 page = 0xffffffff; // prevent stupidity when fbn state tallys nvram size
		SCAN_VAR(page);

		while (page < size && page != END_MARKER)
		{
			m_flashwritemap[page] = 1;
			ScanVar(m_region + page * m_flash_page_size, m_flash_page_size, "block");
			SCAN_VAR(page);
		}
	}
}


//-------------------------------------------------
//  nvram_write - called to write SERFLASH to the
//  .nv file
//-------------------------------------------------

void serflash_nvram_write()
{
#ifdef __PS3__
	if (m_region_file) return;
#endif
	if (m_length % m_flash_page_size) return; // region size must be multiple of flash page size
	int size = m_length / m_flash_page_size;

	UINT32 page = 0;
	while (page < size)
	{
		if (m_flashwritemap[page])
		{
			SCAN_VAR(page);
			ScanVar(m_region + page * m_flash_page_size, m_flash_page_size, "block");
		}
		page++;
	}

	page = END_MARKER;

	SCAN_VAR(page);
}

void serflash_enab_write(UINT8 data)
{
	//logerror("%08x FLASH: enab = %02X\n", m_maincpu->pc(), data);
	m_flash_enab = data;
}

static void flash_change_state(UINT8 state)
{
	m_flash_state = state;

	m_flash_cmd_prev = -1;
	m_flash_cmd_seq = 0;

	m_flash_read_seq = 0;
	m_flash_addr_seq = 0;

	//logerror("flash_change_state - FLASH: state = %s\n", m_flash_state_name[state]);
}

void serflash_cmd_write(UINT8 data)
{
	if (!m_flash_enab)
		return;

	//logerror("%08x FLASH: cmd = %02X (prev = %02X)\n", m_maincpu->pc(), data, m_flash_cmd_prev);

	if (m_flash_cmd_prev == -1)
	{
		m_flash_cmd_prev = data;

		switch (data)
		{
			case 0x00:  // READ
				m_flash_addr_seq = 0;
				break;

			case 0x60:  // BLOCK ERASE
				m_flash_addr_seq = 2; // row address only
				break;

			case 0x70:  // READ STATUS
				flash_change_state( READ_STATUS );
				break;

			case 0x80:  // PAGE / CACHE PROGRAM
				m_flash_addr_seq = 0;
				// this actually seems to be set with the next 2 writes?
				m_flash_page_addr = 0;
				break;

			case 0x90:  // READ ID
				flash_change_state( READ_ID );
				break;

			case 0xff:  // RESET
				flash_change_state( IDLE );
				break;

			default:
			{
				//logerror("%s FLASH: unknown cmd1 = %02X\n", machine().describe_context(), data);
			}
		}
	}
	else
	{
		switch (m_flash_cmd_prev)
		{
			case 0x00:  // READ
				if (data == 0x30)
				{
					if (m_flash_row < m_row_num)
					{
						#ifdef __PS3__
						flash_page_read(m_flash_row, m_flash_page_data, m_flash_page_size);
						#else
						memcpy(m_flash_page_data, m_region + m_flash_row * m_flash_page_size, m_flash_page_size);
						#endif
						m_flash_page_addr = m_flash_col;
						m_flash_page_index = m_flash_row;
					}
					flash_change_state( READ );

					//logerror("%08x FLASH: caching page = %04X\n", m_maincpu->pc(), m_flash_row);
				}
				break;

			case 0x60: // BLOCK ERASE
				if (data==0xd0)
				{
					flash_change_state( BLOCK_ERASE );
					if (m_flash_row < m_row_num)
					{
						m_flashwritemap[m_flash_row] |= 1;
						#ifdef __PS3__
						memset(m_flash_page_data, 0xff, m_flash_page_size); flash_page_write(m_flash_row, m_flash_page_data, m_flash_page_size);
						#else
						memset(m_region + m_flash_row * m_flash_page_size, 0xff, m_flash_page_size);
						#endif
					}
					//bprintf(0, _T("erased block %04x (%08x - %08x)\n"), m_flash_row, m_flash_row * m_flash_page_size,  ((m_flash_row+1) * m_flash_page_size)-1);
				}
				else
				{
					//logerror("unexpected 2nd command after BLOCK ERASE\n");
				}
				break;
			case 0x80:
				if (data==0x10)
				{
					flash_change_state( PAGE_PROGRAM );
					if (m_flash_row < m_row_num)
					{
						#ifdef __PS3__
						m_flashwritemap[m_flash_row] = 1; flash_page_write(m_flash_row, m_flash_page_data, m_flash_page_size);
						#else
						m_flashwritemap[m_flash_row] |= (memcmp(m_region + m_flash_row * m_flash_page_size, m_flash_page_data, m_flash_page_size) != 0);
						memcpy(m_region + m_flash_row * m_flash_page_size, m_flash_page_data, m_flash_page_size);
						#endif
					}
					//bprintf(0, _T("re-written block %04x (%08x - %08x)\n"), m_flash_row, m_flash_row * m_flash_page_size,  ((m_flash_row+1) * m_flash_page_size)-1);
					//bprintf(0, _T("writemap for block %x: %x\n"), m_flash_row, m_flashwritemap[m_flash_row]);
				}
				else
				{
					//logerror("unexpected 2nd command after SPAGE PROGRAM\n");
				}
				break;


			default:
			{
				//logerror("%08x FLASH: unknown cmd2 = %02X (cmd1 = %02X)\n", m_maincpu->pc(), data, m_flash_cmd_prev);
			}
		}
	}
}

void serflash_data_write(UINT8 data)
{
	if (!m_flash_enab)
		return;

	//logerror("flash data write %04x\n", m_flash_page_addr);
	if (m_flash_page_addr < m_flash_page_size)
	{
		m_flash_page_data[m_flash_page_addr] = data;
	}
	m_flash_page_addr++;
}

void serflash_addr_write(UINT8 data)
{
	if (!m_flash_enab)
		return;

	//logerror("%08x FLASH: addr = %02X (seq = %02X)\n", m_maincpu->pc(), data, m_flash_addr_seq);

	switch( m_flash_addr_seq++ )
	{
		case 0:
			m_flash_col = (m_flash_col & 0xff00) | data;
			break;
		case 1:
			m_flash_col = (m_flash_col & 0x00ff) | (data << 8);
			break;
		case 2:
			m_flash_row = (m_flash_row & 0xffff00) | data;
			if (m_row_num <= 256)
			{
				m_flash_addr_seq = 0;
			}
			break;
		case 3:
			m_flash_row = (m_flash_row & 0xff00ff) | (data << 8);
			if (m_row_num <= 65536)
			{
				m_flash_addr_seq = 0;
			}
			break;
		case 4:
			m_flash_row = (m_flash_row & 0x00ffff) | (data << 16);
			m_flash_addr_seq = 0;
			break;
	}
}

UINT8 serflash_io_read()
{
	UINT8 data = 0x00;
//  UINT32 old;

	if (!m_flash_enab)
		return 0xff;

	switch (m_flash_state)
	{
		case READ_ID:
			//old = m_flash_read_seq;

			switch( m_flash_read_seq++ )
			{
				case 0:
					data = 0xEC;    // Manufacturer
					break;
				case 1:
					data = 0xF1;    // Device
					break;
				case 2:
					data = 0x00;    // XX
					break;
				case 3:
					data = 0x15;    // Flags
					m_flash_read_seq = 0;
					break;
			}

			//logerror("%08x FLASH: read %02X from id(%02X)\n", m_maincpu->pc(), data, old);
			break;

		case READ:
			if (m_flash_page_addr > m_flash_page_size-1)
				m_flash_page_addr = m_flash_page_size-1;

			//old = m_flash_page_addr;

			data = m_flash_page_data[m_flash_page_addr++];

			//logerror("%08x FLASH: read data %02X from addr %03X (page %04X)\n", m_maincpu->pc(), data, old, m_flash_page_index);
			break;

		case READ_STATUS:
			// bit 7 = writeable, bit 6 = ready, bit 5 = ready/true ready, bit 1 = fail(N-1), bit 0 = fail
			data = 0xe0;
			//logerror("%08x FLASH: read status %02X\n", m_maincpu->pc(), data);
			break;

		default:
		{
		//  logerror("%08x FLASH: unknown read in state %s\n",0x00/*m_maincpu->pc()*/, m_flash_state_name[m_flash_state]);
		}
	}

	return data;
}

UINT8 serflash_ready_read()
{
	return 1;
}



UINT8 serflash_n3d_flash_read(INT32 offset)
{
	if (m_last_flash_cmd==0x70) return 0xe0;

	if (m_last_flash_cmd==0x00)
	{
		UINT8 retdat = m_flash_page_data[m_flash_page_addr];

		//logerror("n3d_flash_r %02x %04x\n", offset, m_flash_page_addr);

		m_flash_page_addr++;
		return retdat;
	}

	return 0x00;
}


void serflash_n3d_flash_cmd_write(INT32 offset, UINT8 data)
{
	m_last_flash_cmd = data;

	if (data==0x00)
	{
		if (m_flash_addr < m_row_num)
		{
			#ifdef __PS3__
			flash_page_read(m_flash_addr, m_flash_page_data, m_flash_page_size);
			#else
			memcpy(m_flash_page_data, m_region + m_flash_addr * m_flash_page_size, m_flash_page_size);
			#endif
		}
	}
}

void serflash_n3d_flash_addr_write(INT32 offset, UINT8 data)
{
//  logerror("n3d_flash_addr_w %02x %02x\n", offset, data);

	m_flash_addr_seq++;

	if (m_flash_addr_seq==3)
	{
		m_flash_addr = (m_flash_addr & 0xffff00) | data;
		if (m_row_num <= 256)
		{
			m_flash_addr_seq = 0;
			m_flash_page_addr = 0;
			//logerror("set flash block to %08x\n", m_flash_addr);
		}
	}
	if (m_flash_addr_seq==4)
	{
		m_flash_addr = (m_flash_addr & 0xff00ff) | data << 8;
		if (m_row_num <= 65536)
		{
			m_flash_addr_seq = 0;
			m_flash_page_addr = 0;
			//logerror("set flash block to %08x\n", m_flash_addr);
		}
	}
	if (m_flash_addr_seq==5)
	{
		m_flash_addr = (m_flash_addr & 0x00ffff) | data << 16;
		m_flash_addr_seq = 0;
		m_flash_page_addr = 0;
		//logerror("set flash block to %08x\n", m_flash_addr);
	}
}
