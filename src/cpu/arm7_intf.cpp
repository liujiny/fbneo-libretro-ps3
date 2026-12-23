#include "burnint.h"
#include "arm7_intf.h"

//#define DEBUG_LOG

#define MAX_MEMORY	0x80000000 // more than good enough for pgm
#define MAX_MEMORY_AND	(MAX_MEMORY - 1)
#define PAGE_SIZE	0x00001000 // 400 would be better...
#define PAGE_COUNT	(MAX_MEMORY/PAGE_SIZE)
#define PAGE_SHIFT	12	// 0x1000 -> 12 bits
#define PAGE_BYTE_AND	0x00fff	// 0x1000 - 1 (byte align)
#define PAGE_WORD_AND	0x00ffe	// 0x1000 - 2 (word align)
#define PAGE_LONG_AND	0x00ffc // 0x1000 - 4 (ignore last 4 bytes, long align)

#define READ	0
#define WRITE	1
#define FETCH	2

#define L2_SHIFT	8
#define L2_COUNT	(1 << L2_SHIFT)
#define L2_MASK		(L2_COUNT - 1)
#define L1_COUNT	(PAGE_COUNT >> L2_SHIFT)

static UINT8 **membase_l1[3][L1_COUNT]; // 0 read, 1 write, 2 opcode
#if defined(__PS3__)
UINT32 g_arm7_tlb_tag[3] = { 0xffffffffu, 0xffffffffu, 0xffffffffu };
UINT8 *g_arm7_tlb_ptr[3] = { NULL, NULL, NULL };
#define s_last_page_tag g_arm7_tlb_tag
#define s_last_page_ptr g_arm7_tlb_ptr
#else
static UINT32 s_last_page_tag[3] = { 0xffffffffu, 0xffffffffu, 0xffffffffu };
static UINT8 *s_last_page_ptr[3] = { NULL, NULL, NULL };
#endif

static inline void arm7_tlb_invalidate(void)
{
	s_last_page_tag[0] = 0xffffffffu;
	s_last_page_tag[1] = 0xffffffffu;
	s_last_page_tag[2] = 0xffffffffu;
	s_last_page_ptr[0] = NULL;
	s_last_page_ptr[1] = NULL;
	s_last_page_ptr[2] = NULL;
}

static inline UINT8* arm7_get_page(INT32 type, UINT32 addr)
{
	UINT32 page = addr >> PAGE_SHIFT;
	if (s_last_page_tag[type] == page) {
		return s_last_page_ptr[type];
	}
	UINT8 **l2 = membase_l1[type][page >> L2_SHIFT];
	UINT8 *res = l2 ? l2[page & L2_MASK] : NULL;
	s_last_page_tag[type] = page;
	s_last_page_ptr[type] = res;
	return res;
}

static void (*pWriteLongHandler)(UINT32, UINT32) = NULL;
static void (*pWriteWordHandler)(UINT32, UINT16) = NULL;
static void (*pWriteByteHandler)(UINT32, UINT8 ) = NULL;

static UINT16 (*pReadWordHandler)(UINT32) = NULL;
static UINT32 (*pReadLongHandler)(UINT32) = NULL;
static UINT8  (*pReadByteHandler)(UINT32) = NULL;

#if defined(__PS3__)
UINT32 g_arm7_idle_loop = ~0u;
#define Arm7IdleLoop g_arm7_idle_loop
#else
static UINT32 Arm7IdleLoop = ~0;
#endif

extern void arm7_set_irq_line(INT32 irqline, INT32 state);

static void core_set_irq(INT32 /*cpu*/, INT32 irqline, INT32 state)
{
	arm7_set_irq_line(irqline, state);
}

cpu_core_config Arm7Config =
{
	"Arm7",
	Arm7Open,
	Arm7Close,
	Arm7ReadByte,
	Arm7_write_rom_byte,
	Arm7GetActive,
	Arm7TotalCycles,
	Arm7NewFrame,
	Arm7Idle,
	core_set_irq,
	Arm7Run,
	Arm7RunEnd,
	Arm7Reset,
	Arm7Scan,
	Arm7Exit,
	0x80000000,
	0
};

INT32 Arm7GetActive()
{
	return 0;
}

void Arm7Exit() // only one cpu supported
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7Exit called without init\n"));
#endif

	arm7_tlb_invalidate();
	for (INT32 t = 0; t < 3; t++) {
		for (UINT32 i = 0; i < L1_COUNT; i++) {
			if (membase_l1[t][i]) {
				BurnFree(membase_l1[t][i]);
				membase_l1[t][i] = NULL;
			}
		}
	}

	Arm7IdleLoop = ~0;
	
	DebugCPU_ARM7Initted = 0;
}

void Arm7MapMemory(UINT8 *src, UINT32 start, UINT32 finish, INT32 type)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7MapMemory called without init\n"));
	if (start >= MAX_MEMORY || finish >= MAX_MEMORY) bprintf (PRINT_ERROR, _T("Arm7MapMemory memory range unsupported 0x%8.8x-0x%8.8x\n"), start, finish);
#endif
	arm7_tlb_invalidate();

	UINT32 len = (finish-start) >> PAGE_SHIFT;

	for (UINT32 i = 0; i < len+1; i++)
	{
		UINT32 offset = i + (start >> PAGE_SHIFT);
		if (offset >= PAGE_COUNT) break;
		UINT32 l1 = offset >> L2_SHIFT;
		UINT32 l2_idx = offset & L2_MASK;
		UINT8 *page_ptr = src + (i << PAGE_SHIFT);
		arm7_tlb_invalidate();
	for (INT32 t = 0; t < 3; t++) {
			if (type & (1 << t)) {
				if (!membase_l1[t][l1]) {
					membase_l1[t][l1] = (UINT8**)BurnMalloc(L2_COUNT * sizeof(UINT8*));
					if (membase_l1[t][l1]) memset(membase_l1[t][l1], 0, L2_COUNT * sizeof(UINT8*));
				}
				if (membase_l1[t][l1]) membase_l1[t][l1][l2_idx] = page_ptr;
			}
		}
	}
}

void Arm7SetWriteByteHandler(void (*write)(UINT32, UINT8))
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetWriteByteHandler called without init\n"));
#endif

	pWriteByteHandler = write;
}

void Arm7SetWriteWordHandler(void (*write)(UINT32, UINT16))
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetWriteWordHandler called without init\n"));
#endif

	pWriteWordHandler = write;
}

void Arm7SetWriteLongHandler(void (*write)(UINT32, UINT32))
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetWriteLongHandler called without init\n"));
#endif

	pWriteLongHandler = write;
}

void Arm7SetReadByteHandler(UINT8 (*read)(UINT32))
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetReadByteHandler called without init\n"));
#endif

	pReadByteHandler = read;
}

void Arm7SetReadWordHandler(UINT16 (*read)(UINT32))
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetReadWordHandler called without init\n"));
#endif

	pReadWordHandler = read;
}

void Arm7SetReadLongHandler(UINT32 (*read)(UINT32))
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetReadLongHandler called without init\n"));
#endif

	pReadLongHandler = read;
}

void Arm7WriteByte(UINT32 addr, UINT8 data)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7WriteByte called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, %2.2x wb\n"), addr, data);
#endif

	UINT8 *page = arm7_get_page(WRITE, addr);
	if (page != NULL) {
		page[addr & PAGE_BYTE_AND] = data;
		return;
	}

	if (pWriteByteHandler) {
		pWriteByteHandler(addr, data);
	}
}

void Arm7WriteWord(UINT32 addr, UINT16 data)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7WriteWord called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, %8.8x wd\n"), addr, data);
#endif

	UINT8 *page = arm7_get_page(WRITE, addr);
	if (page != NULL) {
#if defined(__PS3__)
		arm7_ppc_st16(page, addr & PAGE_WORD_AND, data);
#else
		*((UINT16*)(page + (addr & PAGE_WORD_AND))) = BURN_ENDIAN_SWAP_INT16(data);
#endif
		return;
	}

	if (pWriteWordHandler) {
		pWriteWordHandler(addr, data);
	}
}

void Arm7WriteLong(UINT32 addr, UINT32 data)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7WriteLong called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, %8.8x wd\n"), addr, data);
#endif

	UINT8 *page = arm7_get_page(WRITE, addr);
	if (page != NULL) {
#if defined(__PS3__)
		arm7_ppc_st32(page, addr & PAGE_LONG_AND, data);
#else
		*((UINT32*)(page + (addr & PAGE_LONG_AND))) = BURN_ENDIAN_SWAP_INT32(data);
#endif
		return;
	}

	if (pWriteLongHandler) {
		pWriteLongHandler(addr, data);
	}
}


UINT8 Arm7ReadByte(UINT32 addr)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7ReadByte called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, rb\n"), addr);
#endif

	UINT8 *page = arm7_get_page(READ, addr);
	if (page != NULL) {
		return page[addr & PAGE_BYTE_AND];
	}

	if (pReadByteHandler) {
		return pReadByteHandler(addr);
	}

	return 0;
}

UINT16 Arm7ReadWord(UINT32 addr)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7ReadWord called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, rl\n"), addr);
#endif

	UINT8 *page = arm7_get_page(READ, addr);
	if (page != NULL) {
#if defined(__PS3__)
		return arm7_ppc_ld16(page, addr & PAGE_WORD_AND);
#else
		return BURN_ENDIAN_SWAP_INT16(*((UINT16*)(page + (addr & PAGE_WORD_AND))));
#endif
	}

	if (pReadWordHandler) {
		return pReadWordHandler(addr);
	}

	return 0;
}

UINT32 Arm7ReadLong(UINT32 addr)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7ReadLong called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, rl\n"), addr);
#endif

	UINT8 *page = arm7_get_page(READ, addr);
	if (page != NULL) {
#if defined(__PS3__)
		return arm7_ppc_ld32(page, addr & PAGE_LONG_AND);
#else
		return BURN_ENDIAN_SWAP_INT32(*((UINT32*)(page + (addr & PAGE_LONG_AND))));
#endif
	}

	if (pReadLongHandler) {
		return pReadLongHandler(addr);
	}

	return 0;
}

UINT16 Arm7FetchWord(UINT32 addr)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7FetchWord called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, rwo\n"), addr);
#endif

	// speed hack -- skip idle loop...
	if (addr == Arm7IdleLoop) {
		Arm7RunEndEatCycles();
	}

	UINT8 *page = arm7_get_page(FETCH, addr);
	if (page != NULL) {
#if defined(__PS3__)
		return arm7_ppc_ld16(page, addr & PAGE_WORD_AND);
#else
		return BURN_ENDIAN_SWAP_INT16(*((UINT16*)(page + (addr & PAGE_WORD_AND))));
#endif
	}

	// good enough for now...
	if (pReadWordHandler) {
		return pReadWordHandler(addr);
	}

	return 0;
}

UINT32 Arm7FetchLong(UINT32 addr)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7FetchLong called without init\n"));
#endif

	addr &= MAX_MEMORY_AND;

#ifdef DEBUG_LOG
	bprintf (PRINT_NORMAL, _T("%5.5x, rlo\n"), addr);
#endif

	// speed hack - skip idle loop...
	if (addr == Arm7IdleLoop) {
		Arm7RunEndEatCycles();
	}

	UINT8 *page = arm7_get_page(FETCH, addr);
	if (page != NULL) {
#if defined(__PS3__)
		return arm7_ppc_ld32(page, addr & PAGE_LONG_AND);
#else
		return BURN_ENDIAN_SWAP_INT32(*((UINT32*)(page + (addr & PAGE_LONG_AND))));
#endif
	}

	// good enough for now...
	if (pReadLongHandler) {
		return pReadLongHandler(addr);
	}

	return 0;
}

void Arm7SetIRQLine(INT32 line, INT32 state)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetIRQLine called without init\n"));
#endif

	if (state == CPU_IRQSTATUS_NONE || state == CPU_IRQSTATUS_ACK) {
		arm7_set_irq_line(line, state);
	}
	else if (CPU_IRQSTATUS_AUTO) {
		arm7_set_irq_line(line, CPU_IRQSTATUS_ACK);
		Arm7Run(0);
		arm7_set_irq_line(line, CPU_IRQSTATUS_NONE);
	}
}

// Set address of idle loop start - speed hack
void Arm7SetIdleLoopAddress(UINT32 address)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7SetIdleLoopAddress called without init\n"));
#endif

	Arm7IdleLoop = address;
}


// For cheats/etc

 void Arm7_write_rom_byte(UINT32 addr, UINT8 data)
{
#if defined FBNEO_DEBUG
	if (!DebugCPU_ARM7Initted) bprintf(PRINT_ERROR, _T("Arm7_write_rom_byte called without init\n"));
#endif
	addr &= MAX_MEMORY_AND;

	// write to rom & ram
	UINT8 *wpage = arm7_get_page(WRITE, addr);
	if (wpage != NULL) {
		wpage[addr & PAGE_BYTE_AND] = data;
	}

	UINT8 *rpage = arm7_get_page(READ, addr);
	if (rpage != NULL) {
		rpage[addr & PAGE_BYTE_AND] = data;
	}

	if (pWriteByteHandler) {
		pWriteByteHandler(addr, data);
	}
}

void Arm7Init( INT32 nCPU ) // only one cpu supported
{
	DebugCPU_ARM7Initted = 1;
	
	arm7_tlb_invalidate();
	memset(membase_l1, 0, sizeof(membase_l1));

	CpuCheatRegister(nCPU, &Arm7Config);
}
