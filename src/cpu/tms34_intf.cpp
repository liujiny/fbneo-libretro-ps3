// TMS34 - cpu interface for MAME 0.127 TMS340x0 cpu core
#include "burnint.h"
#include "tms34/tms34010.h"
#include "tms34_intf.h"

#define MAX_CPUS    4

#define ADDR_BITS   32
#define PAGE_SIZE   0x1000
#define PAGE_SIZE_8 (0x1000 >> 3)
#define PAGE_SHIFT  12
#define PAGE_MASK   0xFFF
#define PAGE_COUNT  (1 << (ADDR_BITS - PAGE_SHIFT))
#define L1_BITS     10
#define L2_BITS     10
#define L1_COUNT    (1 << L1_BITS)
#define L2_COUNT    (1 << L2_BITS)
#define L2_MASK     (L2_COUNT - 1)
#define MAXHANDLER  32
#define PFN(x)      (((x) >> PAGE_SHIFT) & 0xFFFFFu)

#define TMS34_TLB_SIZE    64u
#define TMS34_TLB_MASK    (TMS34_TLB_SIZE - 1u)
#define TMS34_TLB_INVALID 0xFFFFFFFFu

struct Tms34TlbEntry
{
    UINT32 tag;
    UINT8 *ptr;
};

static Tms34TlbEntry s_tms34_tlb[2][TMS34_TLB_SIZE];
UINT32 g_tms34_op_page = TMS34_TLB_INVALID;
const UINT8 *g_tms34_op_ptr = NULL;

static inline void tms34_tlb_flush()
{
    for (UINT32 i = 0; i < TMS34_TLB_SIZE; i++) {
        s_tms34_tlb[0][i].tag = TMS34_TLB_INVALID;
        s_tms34_tlb[0][i].ptr = NULL;
        s_tms34_tlb[1][i].tag = TMS34_TLB_INVALID;
        s_tms34_tlb[1][i].ptr = NULL;
    }
    g_tms34_op_page = TMS34_TLB_INVALID;
    g_tms34_op_ptr = NULL;
}

static inline UINT32 tms34_tlb_hash(UINT32 pfn)
{
    return (pfn ^ (pfn >> 6)) & TMS34_TLB_MASK;
}

static inline UINT16 tms_ld16le(const UINT8 *base, UINT32 off)
{
#if (defined(__PS3__) || defined(__PSL1GHT__)) && defined(WORDS_BIGENDIAN)
    UINT32 v;
    __asm__("lhbrx %0,%1,%2" : "=r"(v) : "b"(base), "r"(off), "m"(*(const UINT16 *)(base + off)));
    return (UINT16)v;
#else
    return BURN_ENDIAN_SWAP_INT16(*(const UINT16 *)(base + off));
#endif
}

static inline void tms_st16le(UINT8 *base, UINT32 off, UINT16 val)
{
#if (defined(__PS3__) || defined(__PSL1GHT__)) && defined(WORDS_BIGENDIAN)
    __asm__("sthbrx %1,%2,%3" : "=m"(*(UINT16 *)(base + off)) : "r"((UINT32)val), "b"(base), "r"(off));
#else
    *(UINT16 *)(base + off) = BURN_ENDIAN_SWAP_INT16(val);
#endif
}

struct TMS34010MemoryMap
{
	INT32 CPU_TYPE;

    /* 2-level page table (rw=0 READ, rw=1 WRITE).
     * Each l1[rw][i] is either:
     *   (uintptr_t)e < MAXHANDLER  -> uniform handler ID for all 1024 L2 pages
     *   (uintptr_t)e >= MAXHANDLER -> heap-allocated UINT8 *[L2_COUNT] table */
    UINT8 **l1[2][L1_COUNT];
	UINT8 *context;

    pTMS34010ReadHandler read[MAXHANDLER];
    pTMS34010WriteHandler write[MAXHANDLER];

	pTMS34010ScanlineRender scanlineRenderCallback;
};

#ifdef __PS3__
static TMS34010MemoryMap *MapStore = NULL;
#else
static TMS34010MemoryMap MapStore[MAX_CPUS];
#endif
static TMS34010MemoryMap *g_mmap = NULL;
static INT32 active_cpu = -1;
static INT32 total_cpus = 0;
static INT32 context_size = 0;

static void tms34_free_map(TMS34010MemoryMap *m)
{
    if (!m) return;
    for (INT32 rw = 0; rw < 2; rw++) {
        for (INT32 i = 0; i < L1_COUNT; i++) {
            if ((uintptr_t)m->l1[rw][i] >= MAXHANDLER) {
                free(m->l1[rw][i]);
            }
            m->l1[rw][i] = NULL;
        }
    }
}

static UINT8 **tms34_ensure_l2(INT32 rw, UINT32 l1_idx)
{
    UINT8 **cur = g_mmap->l1[rw][l1_idx];
    if ((uintptr_t)cur >= MAXHANDLER) {
        return cur;
    }
    UINT8 **l2 = (UINT8 **)malloc(L2_COUNT * sizeof(UINT8 *));
    if (!l2) {
        bprintf(PRINT_ERROR, _T("TMS34010: out of memory allocating L2 page table.\n"));
        return NULL;
    }
    UINT8 *fill = (UINT8 *)cur;
    for (INT32 i = 0; i < L2_COUNT; i++) {
        l2[i] = fill;
    }
    g_mmap->l1[rw][l1_idx] = l2;
    return l2;
}

static inline UINT8 *tms34_lookup(INT32 rw, UINT32 pfn)
{
    Tms34TlbEntry *e = &s_tms34_tlb[rw][tms34_tlb_hash(pfn)];
    if (__builtin_expect(e->tag == pfn, 1)) {
        return e->ptr;
    }
    UINT8 **l1e = g_mmap->l1[rw][pfn >> L2_BITS];
    UINT8 *pr = ((uintptr_t)l1e < MAXHANDLER) ? (UINT8 *)l1e : l1e[pfn & L2_MASK];
    e->tag = pfn;
    e->ptr = pr;
    return pr;
}

static UINT16 default_read(UINT32 address) { return 0; }
static void default_write(UINT32 address, UINT16 value) {}
static void default_shift_op(UINT32,UINT16*){}


static UINT16 IO_read(UINT32 address) { return tms34010_io_register_r(address); }
static void IO_write(UINT32 address, UINT16 value) { tms34010_io_register_w(address, value); }
static UINT16 IO_read020(UINT32 address) { return tms34020_io_register_r(address); }
static void IO_write020(UINT32 address, UINT16 value) { tms34020_io_register_w(address, value); }

static void TMS34010MapReset();

// cheat-engine hook-up
void TMS34010Open(INT32 nCpu)
{
	if (active_cpu != -1)	{
		bprintf(PRINT_ERROR, _T("TMS34010Open(%d); when cpu already open.\n"), nCpu);
	}

	g_mmap = &MapStore[nCpu];
	active_cpu = nCpu;
	tms34_tlb_flush();

	if (g_mmap->context) {
		tms34010_set_context(g_mmap->context);
	}
}

void TMS34010Close()
{
	if (active_cpu == -1)	{
		bprintf(PRINT_ERROR, _T("TMS34010Close() called with no cpu open!\n"));
	}

	if (g_mmap->context) {
		tms34010_get_context(g_mmap->context);
	}

	g_mmap = NULL;
	active_cpu = -1;
}

INT32 TMS34010GetActive()
{
	return active_cpu;
}

void TMS34010WriteCheat(UINT32 address, UINT8 value);
UINT8 TMS34010ReadByte(UINT32 address);

INT32 TMS34010TotalCycles()
{
	return tms34010_total_cycles();
}

void TMS34010SetIRQLine(INT32 cpu, INT32 vector, INT32 status)
{
	tms34010_set_irq_line(vector, status);
}

cpu_core_config TMS34010Config =
{
	"TMS34010",
	TMS34010Open,
	TMS34010Close,
	TMS34010ReadByte,
	TMS34010WriteCheat,
	TMS34010GetActive,
	TMS34010TotalCycles,
	TMS34010NewFrame,
	TMS34010Idle,
	TMS34010SetIRQLine,
	TMS34010Run,
	TMS34010RunEnd,
	TMS34010Reset,
	TMS34010Scan,
	TMS34010Exit,
	0x100000000ULL,
	MB_CHEAT_ENDI_SWAP | 16 // LE (16bit databus) but needs address swap when writing multibyte cheats
};
// end cheat-engine hook-up

static void TMS34010Init_Internal(INT32 nCpu, INT32 nType)
{
	if (nCpu >= MAX_CPUS) {
		bprintf(PRINT_ERROR, _T("TMS340%dInit(%d); cpu number too high, increase MAX_CPUS.\n"), nType, nCpu);
	}

	if (nType != 10 && nType != 20) {
		bprintf(PRINT_ERROR, _T("TMS34010Init_Internal: Bad cpu nType specified.\n"));
	}

	if (nCpu == 0) {
	#ifdef __PS3__
		if (MapStore == NULL) {
			MapStore = (TMS34010MemoryMap*)calloc(MAX_CPUS, sizeof(TMS34010MemoryMap));
			if (MapStore == NULL) {
				bprintf(PRINT_ERROR, _T("TMS34010Init_Internal: unable to allocate map store.\n"));
				return;
			}
		} else {
			for (INT32 i = 0; i < MAX_CPUS; i++) tms34_free_map(&MapStore[i]);
			memset(MapStore, 0, MAX_CPUS * sizeof(TMS34010MemoryMap));
		}
	#else
		for (INT32 i = 0; i < MAX_CPUS; i++) tms34_free_map(&MapStore[i]);
		memset(&MapStore, 0, sizeof(MapStore));
	#endif
		tms34_tlb_flush();
	}

	total_cpus = nCpu + 1;

	TMS34010Open(nCpu);

	g_mmap->CPU_TYPE = nType;

	context_size = tms34010_context_size();
	g_mmap->context = (UINT8*)BurnMalloc(context_size);

	tms34010_init();
	TMS34010SetToShift(default_shift_op);
	TMS34010SetFromShift(default_shift_op);

	// map IO registers
	TMS34010MapReset();
	switch (nType) {
		case 10:
			TMS34010SetHandlers(MAXHANDLER-1, IO_read, IO_write);
			TMS34010MapHandler(MAXHANDLER-1, 0xc0000000, 0xc00001ff, MAP_READ | MAP_WRITE);
			break;
		case 20:
			TMS34010SetHandlers(MAXHANDLER-1, IO_read020, IO_write020);
			TMS34010MapHandler(MAXHANDLER-1, 0xc0000000, 0xc00003ff, MAP_READ | MAP_WRITE);
			break;
	}

	TMS34010Close();

	CpuCheatRegister(nCpu, &TMS34010Config);
}

void TMS34010Init(INT32 nCpu)
{
	TMS34010Init_Internal(nCpu, 10);
}

void TMS34020Init(INT32 nCpu)
{
	TMS34010Init_Internal(nCpu, 20);
}

void TMS34010Exit()
{
	for (INT32 i = 0; i < total_cpus; i++) {
		TMS34010Open(i);
		tms34010_exit();
		tms34_free_map(g_mmap);
		BurnFree(g_mmap->context);
		TMS34010Close();
	}

	total_cpus = 0;
	active_cpu = -1;
	tms34_tlb_flush();
	#ifdef __PS3__
		free(MapStore);
		MapStore = NULL;
	#endif
}

void TMS34010SetCpuCyclesPerFrame(INT32 cpf)
{
	tms34010_set_cycperframe(cpf);
}

void TMS34010SetPixClock(INT32 pxlclock, INT32 pix_per_clock)
{
	tms34010_set_pixclock(pxlclock, pix_per_clock);
}

void TMS34010SetOutputINT(void (*output_int_func)(INT32))
{
	tms34010_set_output_int(output_int_func);
}

void TMS34010SetHaltOnReset(INT32 onoff)
{
	tms34010_set_halt_on_reset(onoff);
}

INT32 TMS34010Run(INT32 cycles)
{
    return tms34010_run(cycles);
}

INT32 TMS34010Idle(INT32 cycles)
{
    return tms34010_idle(cycles);
}

void TMS34010TimerSetCB(void (*timer_cb)())
{
	tms34010_timer_set_cb(timer_cb);
}

void TMS34010TimerSet(INT32 cycles)
{
	tms34010_timer_arm(cycles);
}

void TMS34010NewFrame()
{
	for (INT32 i = 0; i < total_cpus; i++) {
		TMS34010Open(i);
		tms34010_new_frame();
		TMS34010Close();
	}
}

void TMS34010RunEnd()
{
	tms34010_stop();
}

INT32 TMS34010Scan(INT32 nAction)
{
	for (INT32 i = 0; i < total_cpus; i++) {
		TMS34010Open(i);
		tms34010_scan(nAction);
		TMS34010Close();
	}

	return 0;
}

UINT32 TMS34010GetPC()
{
	return tms34010_get_pc();
}

UINT32 TMS34010GetPPC()
{
	bprintf(0, _T("TMS34010GetPPC() not supported.\n"));
	//return tms34010_get_ppc();
	return 0;
}

void TMS34010Reset()
{
	switch (g_mmap->CPU_TYPE) {
		case 10: tms34010_reset(); break;
		case 20: tms34020_reset(); break;
	}
}

void TMS34010GenerateIRQ(UINT32 line)
{
	tms34010_set_irq_line(line, 1);
}

void TMS34010ClearIRQ(UINT32 line)
{
	tms34010_set_irq_line(line, 0);
}

void TMS34010SetScanlineRender(pTMS34010ScanlineRender sr)
{
    g_mmap->scanlineRenderCallback = sr;
}

void TMS34010SetToShift(void (*reader)(UINT32 addr, UINT16 *dst))
{
    tms34010_set_toshift(reader);
}

void TMS34010SetFromShift(void (*writer)(UINT32 addr, UINT16 *src))
{
    tms34010_set_fromshift(writer);
}

INT32 TMS34010GenerateScanline(INT32 line)
{
	tms34010_generate_scanline(line, g_mmap->scanlineRenderCallback);
	return 0;
}

void TMS34010HostWrite(INT32 reg, UINT16 data)
{
	tms34010_host_w(reg, data);
}

void TMS34010HostWriteMask(INT32 reg, UINT16 data, UINT16 mask)
{
	tms34010_host_w_mask(reg, data, mask);
}

UINT16 TMS34010HostRead(INT32 reg)
{
	return tms34010_host_r(reg);
}

UINT8 TMS34010ReadByte(UINT32 address)
{
	address <<= 3;
    UINT8 *pr = tms34_lookup(0, PFN(address));
    if (__builtin_expect((uintptr_t)pr >= MAXHANDLER, 1)) {
        return pr[TOBYTE(address & PAGE_MASK)];
    } else {
        return g_mmap->read[(uintptr_t)pr](address);
    }
}

UINT16 TMS34010ReadWord(UINT32 address)
{
	address <<= 3;
    UINT8 *pr = tms34_lookup(0, PFN(address));
    if (__builtin_expect((uintptr_t)pr >= MAXHANDLER, 1)) {
        return tms_ld16le(pr, TOBYTE(address & PAGE_MASK));
    } else {
        return g_mmap->read[(uintptr_t)pr](address);
	}
}

UINT16 TMS34010ReadOp16Slow(UINT32 byte_addr)
{
	UINT32 bit_addr = byte_addr << 3;
	UINT32 pfn = PFN(bit_addr);
	UINT8 *pr = tms34_lookup(0, pfn);
	if (__builtin_expect((uintptr_t)pr >= MAXHANDLER, 1)) {
		g_tms34_op_page = pfn;
		g_tms34_op_ptr = pr;
		return tms_ld16le(pr, byte_addr & 0x1FFu);
	}
	return g_mmap->read[(uintptr_t)pr](bit_addr);
}

void TMS34010WriteByte(UINT32 address, UINT8 value)
{
	address <<= 3;
    UINT8 *pr = tms34_lookup(1, PFN(address));
    if (__builtin_expect((uintptr_t)pr >= MAXHANDLER, 1)) {
        pr[TOBYTE(address & PAGE_MASK)] = value;
    } else {
        g_mmap->write[(uintptr_t)pr](address, value);
    }
}

void TMS34010WriteWord(UINT32 address, UINT16 value)
{
	address <<= 3;
    UINT8 *pr = tms34_lookup(1, PFN(address));
    if (__builtin_expect((uintptr_t)pr >= MAXHANDLER, 1)) {
        tms_st16le(pr, TOBYTE(address & PAGE_MASK), value);
    } else {
        g_mmap->write[(uintptr_t)pr](address, value);
    }
}

void TMS34010WriteCheat(UINT32 address, UINT8 value) // for cheat-engine
{
	address <<= 3; // cheat.dat format is not in bit-address. *kludge*

    UINT8 *pr = tms34_lookup(1, PFN(address));
    if ((uintptr_t)pr >= MAXHANDLER) {
        pr[TOBYTE(address & PAGE_MASK)] = value;
    } else {
        g_mmap->write[(uintptr_t)pr](address, value);
	}

    pr = tms34_lookup(0, PFN(address));
    if ((uintptr_t)pr >= MAXHANDLER) {
        pr[TOBYTE(address & PAGE_MASK)] = value;
	}
}

static void TMS34010MapReset()
{
    tms34_free_map(g_mmap);
    for (int handler = 0; handler < MAXHANDLER; handler++) {
        g_mmap->read[handler] = default_read;
        g_mmap->write[handler] = default_write;
    }
    tms34_tlb_flush();
}

static void tms34_set_range_uniform(UINT8 *val, UINT32 start, UINT32 end, UINT8 type)
{
    if (end < start) return;
    const UINT32 start_page = PFN(start);
    const UINT32 end_page = PFN(end);

    for (INT32 rw = 0; rw < 2; rw++) {
        if (rw == 0 && !(type & MAP_READ)) continue;
        if (rw == 1 && !(type & MAP_WRITE)) continue;

        UINT32 page = start_page;
        while (page <= end_page) {
            const UINT32 l1_idx = page >> L2_BITS;
            const UINT32 sub_start = page & L2_MASK;
            const UINT32 rem_in_l1 = L2_COUNT - sub_start;
            const UINT32 rem_total = (end_page - page) + 1u;
            const UINT32 count = (rem_total < rem_in_l1) ? rem_total : rem_in_l1;

            if (sub_start == 0 && count == L2_COUNT) {
                if ((uintptr_t)g_mmap->l1[rw][l1_idx] >= MAXHANDLER) {
                    free(g_mmap->l1[rw][l1_idx]);
                }
                g_mmap->l1[rw][l1_idx] = (UINT8 **)val;
            } else {
                UINT8 **cur = g_mmap->l1[rw][l1_idx];
                if ((uintptr_t)cur < MAXHANDLER && (UINT8 *)cur == val) {
                    /* Already uniform with the same handler ID: avoid L2 allocation */
                } else {
                    UINT8 **l2 = tms34_ensure_l2(rw, l1_idx);
                    if (l2) {
                        for (UINT32 j = 0; j < count; j++) {
                            l2[sub_start + j] = val;
                        }
                    }
                }
            }
            page += count;
        }
    }
    tms34_tlb_flush();
}

void TMS34010MapMemory(UINT8 *mem, UINT32 start, UINT32 end, UINT8 type)
{
    if (end < start) return;
    const UINT32 start_page = PFN(start);
    const UINT32 end_page = PFN(end);

    for (INT32 rw = 0; rw < 2; rw++) {
        if (rw == 0 && !(type & MAP_READ)) continue;
        if (rw == 1 && !(type & MAP_WRITE)) continue;

        UINT32 page = start_page;
        UINT32 offset_pages = 0;
        while (page <= end_page) {
            const UINT32 l1_idx = page >> L2_BITS;
            const UINT32 sub_start = page & L2_MASK;
            const UINT32 rem_in_l1 = L2_COUNT - sub_start;
            const UINT32 rem_total = (end_page - page) + 1u;
            const UINT32 count = (rem_total < rem_in_l1) ? rem_total : rem_in_l1;

            UINT8 **l2 = tms34_ensure_l2(rw, l1_idx);
            if (l2) {
                for (UINT32 j = 0; j < count; j++) {
                    l2[sub_start + j] = mem + ((size_t)(offset_pages + j) * PAGE_SIZE_8);
                }
            }
            page += count;
            offset_pages += count;
        }
    }
    tms34_tlb_flush();
}

void TMS34010UnmapMemory(UINT32 start, UINT32 end, UINT8 type)
{
    tms34_set_range_uniform(NULL, start, end, type);
}

void TMS34010MapHandler(uintptr_t num, UINT32 start, UINT32 end, UINT8 type)
{
    tms34_set_range_uniform((UINT8 *)num, start, end, type);
}

void TMS34010UnmapHandler(INT32 start, UINT32 end, UINT8 type)
{
    tms34_set_range_uniform(NULL, (UINT32)start, end, type);
}

int TMS34010SetReadHandler(UINT32 num, pTMS34010ReadHandler handler)
{
    if (num >= MAXHANDLER)
        return 1;
    g_mmap->read[num] = handler;
    return 0;
}

int TMS34010SetWriteHandler(UINT32 num, pTMS34010WriteHandler handler)
{
    if (num >= MAXHANDLER)
        return 1;
    g_mmap->write[num] = handler;
    return 0;
}

int TMS34010SetHandlers(UINT32 num, pTMS34010ReadHandler rhandler, pTMS34010WriteHandler whandler)
{
    if (num >= MAXHANDLER)
        return 1;
    g_mmap->read[num] = rhandler;
    g_mmap->write[num] = whandler;
    return 0;
}

