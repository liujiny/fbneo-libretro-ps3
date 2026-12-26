/********************************************************************
 Hyperstone cpu emulator
 written by Pierpaolo Prazzoli

 All the types are compatible, but they have different IRAM size and cycles

 Hyperstone models:

 16 bits
 - E1-16T
 - E1-16XT
 - E1-16XS
 - E1-16XSR

 32bits
 - E1-32N   or  E1-32T
 - E1-32XN  or  E1-32XT
 - E1-32XS
 - E1-32XSR

 Hynix models:

 16 bits
 - GMS30C2116
 - GMS30C2216

 32bits
 - GMS30C2132
 - GMS30C2232

 TODO:
 - some wrong cycle counts

 CHANGELOG:

 Pierpaolo Prazzoli
 - Fixed LDxx.N/P/S opcodes not to increment the destination register when
   it's the same as the source or "next source" one.

 Pierpaolo Prazzoli
 - Removed nested delays
 - Added better delay branch support
 - Fixed PC seen by a delay instruction, because a delay instruction
   should use the delayed PC (thus allowing the execution of software
   opcodes too)

 Tomasz Slanina
 - Fixed delayed branching for delay instructions longer than 2 bytes

 Pierpaolo Prazzoli
 - Added and fixed Timer without hack

 Tomasz Slanina
 - Fixed MULU/MULS
 - Fixed Carry in ADDC/SUBC

 Pierpaolo Prazzoli
 - Fixed software opcodes used as delay instructions
 - Added nested delays

 Tomasz Slanina
 - Added "undefined" C flag to shift left instructions

 Pierpaolo Prazzoli
 - Added interrupts-block for delay instructions
 - Fixed get_emu_code_addr
 - Added LDW.S and STW.S instructions
 - Fixed floating point opcodes

 Tomasz Slanina
 - interrputs after call and before frame are prohibited now
 - emulation of FCR register
 - Floating point opcodes (preliminary)
 - Fixed stack addressing in RET/FRAME opcodes
 - Fixed bug in SET_RS macro
 - Fixed bug in return opcode (S flag)
 - Added C/N flags calculation in add/adc/addi/adds/addsi and some shift opcodes
 - Added writeback to ROL
 - Fixed ROL/SAR/SARD/SHR/SHRD/SHL/SHLD opcode decoding (Local/Global regs)
 - Fixed I and T flag in RET opcode
 - Fixed XX/XM opcodes
 - Fixed MOV opcode, when RD = PC
 - Fixed execute_trap()
 - Fixed ST opcodes, when when RS = SR
 - Added interrupts
 - Fixed I/O addressing

 Pierpaolo Prazzoli
 - Fixed fetch
 - Fixed decode of hyperstone_xm opcode
 - Fixed 7 bits difference number in FRAME / RET instructions
 - Some debbugger fixes
 - Added generic registers decode function
 - Some other little fixes.

 MooglyGuy 29/03/2004
    - Changed MOVI to use unsigned values instead of signed, correcting
      an ugly glitch when loading 32-bit immediates.
 Pierpaolo Prazzoli
    - Same fix in get_const

 MooglyGuy - 02/27/04
    - Fixed delayed branching
    - const_val for CALL should always have bit 0 clear

 Pierpaolo Prazzoli - 02/25/04
    - Fixed some wrong addresses to address local registers instead of memory
    - Fixed FRAME and RET instruction
    - Added preliminary I/O space
    - Fixed some load / store instructions

 Pierpaolo Prazzoli - 02/20/04
    - Added execute_exception function
    - Added FL == 0 always interpreted as 16

 Pierpaolo Prazzoli - 02/19/04
    - Changed the reset to use the execute_trap(reset) which should be right to set
      the initiale state of the cpu
    - Added Trace exception
    - Set of T flag in RET instruction
    - Set I flag in interrupts entries and resetted by a RET instruction
    - Added correct set instruction for SR

 Pierpaolo Prazzoli - 10/26/03
    - Changed get_lrconst to get_const and changed it to use the removed GET_CONST_RR
      macro.
    - Removed the High flag used in some opcodes, it should be used only in
      MOV and MOVI instruction.
    - Fixed MOV and MOVI instruction.
    - Set to 1 FP is SR register at reset.
      (From the doc: A Call, Trap or Software instruction increments the FP and sets FL
      to 6, thus creating a new stack frame with the length of 6 registers).

 MooglyGuy - 10/25/03
    - Fixed CALL enough that it at least jumps to the right address, no word
      yet as to whether or not it's working enough to return.
    - Added get_lrconst() to get the const value for the CALL operand, since
      apparently using immediate_value() was wrong. The code is ugly, but it
      works properly. Vampire 1/2 now gets far enough to try to test its RAM.
    - Just from looking at it, CALL apparently doesn't frame properly. I'm not
      sure about FRAME, but perhaps it doesn't work properly - I'm not entirely
      positive. The return address when vamphalf's memory check routine is
      called at FFFFFD7E is stored in register L8, and then the RET instruction
      at the end of the routine uses L1 as the return address, so that might
      provide some clues as to how it works.
    - I'd almost be willing to bet money that there's no framing at all since
      the values in L0 - L15 as displayed by the debugger would change during a
      CALL or FRAME operation. I'll look when I'm in the mood.
    - The mood struck me, and I took a look at SET_L_REG and GET_L_REG.
      Apparently no matter what the current frame pointer is they'll always use
      local_regs[0] through local_regs[15].

 MooglyGuy - 08/20/03
    - Added H flag support for MOV and MOVI
    - Changed init routine to set S flag on boot. Apparently the CPU defaults to
      supervisor mode as opposed to user mode when it powers on, as shown by the
      vamphalf power-on routines. Makes sense, too, since if the machine booted
      in user mode, it would be impossible to get into supervisor mode.

 Pierpaolo Prazzoli - 08/19/03
    - Added check for D_BIT and S_BIT where PC or SR must or must not be denoted.
      (movd, divu, divs, ldxx1, ldxx2, stxx1, stxx2, mulu, muls, set, mul
      call, chk)

 MooglyGuy - 08/17/03
    - Working on support for H flag, nothing quite done yet
    - Added trap Range Error for CHK PC, PC
    - Fixed relative jumps, they have to be taken from the opcode following the
      jump minstead of the jump opcode itself.

 Pierpaolo Prazzoli - 08/17/03
    - Fixed get_pcrel() when OP & 0x80 is set.
    - Decremented PC by 2 also in MOV, ADD, ADDI, SUM, SUB and added the check if
      D_BIT is not set. (when pc is changed they are implicit branch)

 MooglyGuy - 08/17/03
    - Implemented a crude hack to set FL in the SR to 6, since according to the docs
      that's supposed to happen each time a trap occurs, apparently including when
      the processor starts up. The 3rd opcode executed in vamphalf checks to see if
      the FL flag in SR 6, so it's apparently the "correct" behaviour despite the
      docs not saying anything on it. If FL is not 6, the branch falls through and
      encounters a CHK PC, L2, which at that point will always throw a range trap.
      The range trap vector contains 00000000 (CHK PC, PC), which according to the
      docs will always throw a range trap (which would effectively lock the system).
      This revealed a bug: CHK PC, PC apparently does not throw a range trap, which
      needs to be fixed. Now that the "correct" behaviour is hacked in with the FL
      flags, it reveals yet another bug in that the branch is interpreted as being
      +0x8700. This means that the PC then wraps around to 000082B0, give or take
      a few bytes. While it does indeed branch to valid code, I highly doubt that
      this is the desired effect. Check for signed/unsigned relative branch, maybe?

 MooglyGuy - 08/16/03
    - Fixed the debugger at least somewhat so that it displays hex instead of decimal,
      and so that it disassembles opcodes properly.
    - Fixed hyperstone_execute() to increment PC *after* executing the opcode instead of
      before. This is probably why vamphalf was booting to fffffff8, but executing at
      fffffffa instead.
    - Changed execute_trap to decrement PC by 2 so that the next opcode isn't skipped
      after a trap
    - Changed execute_br to decrement PC by 2 so that the next opcode isn't skipped
      after a branch
    - Changed hyperstone_movi to decrement PC by 2 when G0 (PC) is modified so that the
      next opcode isn't skipped after a branch
    - Changed hyperstone_movi to default to a UINT32 being moved into the register
      as opposed to a UINT8. This is wrong, the bit width is quite likely to be
      dependent on the n field in the Rimm instruction type. However, vamphalf uses
      MOVI G0,[FFFF]FBAC (n=$13) since there's apparently no absolute branch opcode.
      What kind of CPU is this that it doesn't have an absolute jump in its branch
      instructions and you have to use an immediate MOV to do an abs. jump!?
    - Replaced usage of logerror() with smf's verboselog()

*********************************************************************/

#include "burnint.h"
#include "e132xs.h"
#include "e132xs_intf.h"

#ifdef __PS3__
// On PS3: allocate dynamically on demand to save 8.0 MB of BSS memory for CV1000 and other non-E132XS drivers
static UINT8 **mem[2] = {NULL, NULL};
#else
static UINT8 *mem[2][0x100000];
#endif

static void (*write_byte_handler)(UINT32,UINT8);
static void (*write_word_handler)(UINT32,UINT16);
static void (*write_dword_handler)(UINT32,UINT32);
static UINT8 (*read_byte_handler)(UINT32);
static UINT16 (*read_word_handler)(UINT32);
static UINT32 (*read_dword_handler)(UINT32);

static void (*io_write_dword_handler)(UINT32,UINT32);
static UINT32 (*io_read_dword_handler)(UINT32);

void E132XSSetWriteByteHandler(void (*handler)(UINT32,UINT8))
{
	write_byte_handler = handler;
}

void E132XSSetWriteWordHandler(void (*handler)(UINT32,UINT16))
{
	write_word_handler = handler;
}

static UINT8 *s_e132xs_mvram_ptr = NULL;
static UINT32 s_e132xs_mvram_base = 0;
static UINT32 s_e132xs_mvram_mask = 0;

void E132XSSetMaskedVidRAM(UINT32 base, UINT32 mask, UINT8 *ptr)
{
	s_e132xs_mvram_base = base;
	s_e132xs_mvram_mask = mask;
	s_e132xs_mvram_ptr = ptr;
}

void E132XSSetWriteLongHandler(void (*handler)(UINT32,UINT32))
{
	write_dword_handler = handler;
}

void E132XSSetReadByteHandler(UINT8 (*handler)(UINT32))
{
	read_byte_handler = handler;
}

void E132XSSetReadWordHandler(UINT16 (*handler)(UINT32))
{
	read_word_handler = handler;
}

void E132XSSetReadLongHandler(UINT32 (*handler)(UINT32))
{
	read_dword_handler = handler;
}

void E132XSSetIOWriteHandler(void (*handler)(UINT32,UINT32))
{
	io_write_dword_handler = handler;
}

void E132XSSetIOReadHandler(UINT32 (*handler)(UINT32))
{
	io_read_dword_handler = handler;
}

#define E132XS_TLB_SIZE		64u
#define E132XS_TLB_MASK		(E132XS_TLB_SIZE - 1u)
#define E132XS_TLB_INVALID	0xffffffffu

struct E132xsTlbEntry {
	UINT32 tag;
	uintptr_t bias;
};

static E132xsTlbEntry s_e132xs_dtlb_r[E132XS_TLB_SIZE];
static E132xsTlbEntry s_e132xs_dtlb_w[E132XS_TLB_SIZE];
static UINT32 s_e132xs_op_page = E132XS_TLB_INVALID;
static uintptr_t s_e132xs_op_base = 0;

static inline void e132xs_tlb_flush(void)
{
	for (UINT32 i = 0; i < E132XS_TLB_SIZE; i++) {
		s_e132xs_dtlb_r[i].tag = E132XS_TLB_INVALID;
		s_e132xs_dtlb_r[i].bias = 0;
		s_e132xs_dtlb_w[i].tag = E132XS_TLB_INVALID;
		s_e132xs_dtlb_w[i].bias = 0;
	}
	s_e132xs_op_page = E132XS_TLB_INVALID;
	s_e132xs_op_base = 0;
}

static inline UINT32 e132xs_tlb_hash(UINT32 page)
{
	return (page ^ (page >> 6)) & E132XS_TLB_MASK;
}

static inline UINT16 e132xs_ld16le(uintptr_t addr)
{
#if defined(__PS3__) || defined(__PSL1GHT__)
	UINT16 v;
	__asm__("lhbrx %0, 0, %1" : "=r"(v) : "b"(addr), "m"(*(const char (*)[2])addr));
	return v;
#else
	UINT16 v;
	memcpy(&v, (const void*)addr, 2);
	return BURN_ENDIAN_SWAP_INT16(v);
#endif
}

static inline void e132xs_st16le(uintptr_t addr, UINT16 v)
{
#if defined(__PS3__) || defined(__PSL1GHT__)
	__asm__("sthbrx %1, 0, %2" : "=m"(*(char (*)[2])addr) : "r"(v), "b"(addr));
#else
	v = BURN_ENDIAN_SWAP_INT16(v);
	memcpy((void*)addr, &v, 2);
#endif
}

void E132XSMapMemory(UINT8 *ptr, UINT32 start, UINT32 end, INT32 flags)
{
	start >>= 12;
	end >>= 12;

	for (UINT32 i = 0; i < (end - start) + 1; i++)
	{
		if (flags & MAP_READ) mem[0][start + i] = (ptr == NULL) ? NULL : (ptr + (i << 12));
		if (flags & MAP_WRITE) mem[1][start + i] = (ptr == NULL) ? NULL : (ptr + (i << 12));
	}
	e132xs_tlb_flush();
}

static inline UINT8 program_read_byte_16be(UINT32 address)
{
	UINT32 page = address >> 12;
	E132xsTlbEntry *e = &s_e132xs_dtlb_r[e132xs_tlb_hash(page)];
	if (__builtin_expect(e->tag == page, 1)) {
		return *(const UINT8*)(e->bias + (address ^ 1u));
	}
	UINT8 *ptr = mem[0][page];
	if (__builtin_expect(ptr != NULL, 1)) {
		uintptr_t bias = (uintptr_t)ptr - ((uintptr_t)page << 12);
		e->tag = page;
		e->bias = bias;
		return *(const UINT8*)(bias + (address ^ 1u));
	}
	if (read_byte_handler) {
		return read_byte_handler(address);
	}
	return 0;
}

static inline UINT16 program_read_word_16be(UINT32 address)
{
	UINT32 page = address >> 12;
	E132xsTlbEntry *e = &s_e132xs_dtlb_r[e132xs_tlb_hash(page)];
	if (__builtin_expect(e->tag == page, 1)) {
		return e132xs_ld16le(e->bias + (address & ~1u));
	}
	UINT8 *ptr = mem[0][page];
	if (__builtin_expect(ptr != NULL, 1)) {
		uintptr_t bias = (uintptr_t)ptr - ((uintptr_t)page << 12);
		e->tag = page;
		e->bias = bias;
		return e132xs_ld16le(bias + (address & ~1u));
	}
	if (read_word_handler) {
		return read_word_handler(address);
	}
	return 0;
}

static inline UINT32 program_read_dword_32be(UINT32 address)
{
	UINT32 page = address >> 12;
	E132xsTlbEntry *e = &s_e132xs_dtlb_r[e132xs_tlb_hash(page)];
	if (__builtin_expect(e->tag == page, 1)) {
		uintptr_t p = e->bias + (address & ~1u);
		return ((UINT32)e132xs_ld16le(p) << 16) | (UINT32)e132xs_ld16le(p + 2);
	}
	UINT8 *ptr = mem[0][page];
	if (__builtin_expect(ptr != NULL, 1)) {
		uintptr_t bias = (uintptr_t)ptr - ((uintptr_t)page << 12);
		e->tag = page;
		e->bias = bias;
		uintptr_t p = bias + (address & ~1u);
		return ((UINT32)e132xs_ld16le(p) << 16) | (UINT32)e132xs_ld16le(p + 2);
	}
	if (read_dword_handler) {
		return read_dword_handler(address);
	}
	return 0;
}

static inline UINT16 cpu_readop16(UINT32 address)
{
	UINT32 page = address >> 12;
	if (__builtin_expect(page == s_e132xs_op_page, 1)) {
		return e132xs_ld16le(s_e132xs_op_base + (address & ~1u));
	}
	UINT8 *ptr = mem[0][page];
	if (__builtin_expect(ptr != NULL, 1)) {
		s_e132xs_op_page = page;
		s_e132xs_op_base = (uintptr_t)ptr - ((uintptr_t)page << 12);
		return e132xs_ld16le(s_e132xs_op_base + (address & ~1u));
	}
	if (read_word_handler) {
		return read_word_handler(address);
	}
	return 0;
}

static inline void program_write_byte_16be(UINT32 address, UINT8 data)
{
	UINT32 page = address >> 12;
	E132xsTlbEntry *e = &s_e132xs_dtlb_w[e132xs_tlb_hash(page)];
	if (__builtin_expect(e->tag == page, 1)) {
		*(UINT8*)(e->bias + (address ^ 1u)) = data;
		return;
	}
	UINT8 *ptr = mem[1][page];
	if (__builtin_expect(ptr != NULL, 1)) {
		uintptr_t bias = (uintptr_t)ptr - ((uintptr_t)page << 12);
		e->tag = page;
		e->bias = bias;
		*(UINT8*)(bias + (address ^ 1u)) = data;
		return;
	}
	if (write_byte_handler) {
		write_byte_handler(address, data);
	}
}

static inline void program_write_word_16be(UINT32 address, UINT16 data)
{
	UINT32 page = address >> 12;
	E132xsTlbEntry *e = &s_e132xs_dtlb_w[e132xs_tlb_hash(page)];
	if (__builtin_expect(e->tag == page, 1)) {
		e132xs_st16le(e->bias + (address & ~1u), data);
		return;
	}
	if (__builtin_expect(s_e132xs_mvram_ptr != NULL && ((address & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base), 0)) {
		if (!(data & 0x8000u)) {
			e132xs_st16le((uintptr_t)s_e132xs_mvram_ptr + (address & (s_e132xs_mvram_mask & ~1u)), data);
		}
		return;
	}
	UINT8 *ptr = mem[1][page];
	if (__builtin_expect(ptr != NULL, 1)) {
		uintptr_t bias = (uintptr_t)ptr - ((uintptr_t)page << 12);
		e->tag = page;
		e->bias = bias;
		e132xs_st16le(bias + (address & ~1u), data);
		return;
	}
	if (write_word_handler) {
		write_word_handler(address, data);
	}
}

static inline void program_write_dword_32be(UINT32 address, UINT32 data)
{
	UINT32 page = address >> 12;
	E132xsTlbEntry *e = &s_e132xs_dtlb_w[e132xs_tlb_hash(page)];
	if (__builtin_expect(e->tag == page, 1)) {
		uintptr_t p = e->bias + (address & ~1u);
		e132xs_st16le(p, (UINT16)(data >> 16));
		e132xs_st16le(p + 2, (UINT16)data);
		return;
	}
	if (__builtin_expect(s_e132xs_mvram_ptr != NULL && ((address & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base), 1)) {
		UINT32 t = data & 0x80008000u;
		if (t != 0x80008000u) {
			uintptr_t p = (uintptr_t)s_e132xs_mvram_ptr + (address & (s_e132xs_mvram_mask & ~3u));
			if (!(data & 0x80000000u)) e132xs_st16le(p,     (UINT16)(data >> 16));
			if (!(data & 0x00008000u)) e132xs_st16le(p + 2, (UINT16)data);
		}
		return;
	}
	UINT8 *ptr = mem[1][page];
	if (__builtin_expect(ptr != NULL, 1)) {
		uintptr_t bias = (uintptr_t)ptr - ((uintptr_t)page << 12);
		e->tag = page;
		e->bias = bias;
		uintptr_t p = bias + (address & ~1u);
		e132xs_st16le(p, (UINT16)(data >> 16));
		e132xs_st16le(p + 2, (UINT16)data);
		return;
	}
	if (write_dword_handler) {
		write_dword_handler(address, data);
	}
}

static void io_write_dword_32be(UINT32 address, UINT32 data)
{
//	bprintf (0, _T("IOL32: %8.8x %8.8x\n"), address,data);

	if (io_write_dword_handler) {
		io_write_dword_handler(address, data);
		return;
	}
}

static UINT32 io_read_dword_32be(UINT32 address)
{
//	bprintf (0, _T("IORL32: %8.8x\n"), address);

	if (io_read_dword_handler) {
		return io_read_dword_handler(address);
	}

	return 0;
}

#define CONCAT_64(A, B)		((((UINT64)(A))<<32) | (UINT32)(B))
#define EXTRACT_64HI(A) 	(((UINT64)(A)) >> 32)
#define EXTRACT_64LO(A)		((A) & 0xffffffff)

static UINT64 mulu_32x32(UINT32 a, UINT32 b)
{
	return (UINT64)(((UINT64)a) * ((UINT64)b));
}

#ifdef MAME_DEBUG
#define DEBUG_PRINTF(x) do { osd_printf_debug x; } while (0)
#else
#define DEBUG_PRINTF(x) do { } while (0)
#endif

// set C in adds/addsi/subs/sums
#define SETCARRYS 0
#define MISSIONCRAFT_FLAGS 1

/* Registers */

/* Internal registers */

#define SREG  (decode)->src_value
#define SREGF (decode)->next_src_value
#define DREG  (decode)->dst_value
#define DREGF (decode)->next_dst_value
#define EXTRA_U (decode)->extra.u
#define EXTRA_S (decode)->extra.s

#define SET_SREG( _data_ )  ((decode)->src_is_local ? set_local_register((decode)->src, (UINT32)_data_) : set_global_register((decode)->src, (UINT32)_data_))
#define SET_SREGF( _data_ ) ((decode)->src_is_local ? set_local_register((decode)->src + 1, (UINT32)_data_) : set_global_register((decode)->src + 1, (UINT32)_data_))
#define SET_DREG( _data_ )  ((decode)->dst_is_local ? set_local_register((decode)->dst, (UINT32)_data_) : set_global_register((decode)->dst, (UINT32)_data_))
#define SET_DREGF( _data_ ) ((decode)->dst_is_local ? set_local_register((decode)->dst + 1, (UINT32)_data_) : set_global_register((decode)->dst + 1, (UINT32)_data_))

#define SRC_IS_PC      (!(decode)->src_is_local && (decode)->src == PC_REGISTER)
#define DST_IS_PC      (!(decode)->dst_is_local && (decode)->dst == PC_REGISTER)
#define SRC_IS_SR      (!(decode)->src_is_local && (decode)->src == SR_REGISTER)
#define DST_IS_SR      (!(decode)->dst_is_local && (decode)->dst == SR_REGISTER)
#define SAME_SRC_DST   (decode)->same_src_dst
#define SAME_SRC_DSTF  (decode)->same_src_dstf
#define SAME_SRCF_DST  (decode)->same_srcf_dst

/* Delay information */
struct delay_info
{
	INT32   delay_cmd;
	UINT32  delay_pc;
};

// CPU registers
static UINT32  m_global_regs[32];
static UINT32  m_local_regs[64];

static UINT8 internal_ram[0x4000];

/* internal stuff */
static UINT32  m_ppc;          // previous pc
static UINT16  m_op;           // opcode
static UINT32  m_trap_entry;   // entry point to get trap address

static UINT8   m_clock_scale_mask;
static UINT8   m_clock_scale;
static UINT8   m_clock_cycles_1;
static UINT8   m_clock_cycles_2;
static UINT8   m_clock_cycles_4;
static UINT8   m_clock_cycles_6;

static UINT64  m_tr_base_cycles;
static UINT32  m_tr_base_value;
static UINT32  m_tr_clocks_per_tick;
static UINT8   m_timer_int_pending;

static INT32 timer_time;
static INT32 timer_param;
static INT32 m_hold_irq;

static delay_info m_delay;

static INT32 m_instruction_length;
static INT32 m_intblock;

// other internal state
static int		m_icount;
static UINT64	itotal_cycles; // internal total cycles (timers etc)
static UINT64	utotal_cycles; // user-total cycles (E132XSTotalCycles() / E132XSNewFrame() etc..)
static INT32	n_cycles;
static INT32    sleep_until_int;

struct regs_decode
{
	UINT8   src, dst;       // destination and source register code
	UINT32  src_value;      // current source register value
	UINT32  next_src_value; // current next source register value
	UINT32  dst_value;      // current destination register value
	UINT32  next_dst_value; // current next destination register value
	UINT8   sub_type;       // sub type opcode (for DD and X_CODE bits)
	union
	{
		UINT32 u;
		INT32  s;
	} extra;                // extra value such as immediate value, const, pcrel, ...
	UINT8   src_is_local;
	UINT8   dst_is_local;
	UINT8   same_src_dst;
	UINT8   same_src_dstf;
	UINT8   same_srcf_dst;
};

/* Return the entry point for a determinated trap */
static UINT32 get_trap_addr(UINT8 trapno)
{
	UINT32 addr;
	if( m_trap_entry == 0xffffff00 ) /* @ MEM3 */
	{
		addr = trapno * 4;
	}
	else
	{
		addr = (63 - trapno) * 4;
	}
	addr |= m_trap_entry;

	return addr;
}

/* Return the entry point for a determinated emulated code (the one for "extend" opcode is reserved) */
static UINT32 get_emu_code_addr(UINT8 num) /* num is OP */
{
	UINT32 addr;
	if( m_trap_entry == 0xffffff00 ) /* @ MEM3 */
	{
		addr = (m_trap_entry - 0x100) | ((num & 0xf) << 4);
	}
	else
	{
		addr = m_trap_entry | (0x10c | ((0xcf - num) << 4));
	}
	return addr;
}

static void hyperstone_set_trap_entry(int which)
{
	switch( which )
	{
		case E132XS_ENTRY_MEM0:
			m_trap_entry = 0x00000000;
			break;

		case E132XS_ENTRY_MEM1:
			m_trap_entry = 0x40000000;
			break;

		case E132XS_ENTRY_MEM2:
			m_trap_entry = 0x80000000;
			break;

		case E132XS_ENTRY_MEM3:
			m_trap_entry = 0xffffff00;
			break;

		case E132XS_ENTRY_IRAM:
			m_trap_entry = 0xc0000000;
			break;

		default:
			DEBUG_PRINTF(("Set entry point to a reserved value: %d\n", which));
			break;
	}
}

#define OP              m_op
#define PPC             m_ppc //previous pc
#define PC              m_global_regs[0] //Program Counter
#define SR              m_global_regs[1] //Status Register
#define FER             m_global_regs[2] //Floating-Point Exception Register
// 03 - 15  General Purpose Registers
// 16 - 17  Reserved
#define SP              m_global_regs[18] //Stack Pointer
#define UB              m_global_regs[19] //Upper Stack Bound
#define BCR             m_global_regs[20] //Bus Control Register
#define TPR             m_global_regs[21] //Timer Prescaler Register
#define TCR             m_global_regs[22] //Timer Compare Register
#define TR              compute_tr() //Timer Register
#define WCR             m_global_regs[24] //Watchdog Compare Register
#define ISR             m_global_regs[25] //Input Status Register
#define FCR             m_global_regs[26] //Function Control Register
#define MCR             m_global_regs[27] //Memory Control Register
// 28 - 31  Reserved

/* SR flags */
#define GET_C                   ( SR & 0x00000001)      // bit 0 //CARRY
#define GET_Z                   ((SR & 0x00000002)>>1)  // bit 1 //ZERO
#define GET_N                   ((SR & 0x00000004)>>2)  // bit 2 //NEGATIVE
#define GET_V                   ((SR & 0x00000008)>>3)  // bit 3 //OVERFLOW
#define GET_M                   ((SR & 0x00000010)>>4)  // bit 4 //CACHE-MODE
#define GET_H                   ((SR & 0x00000020)>>5)  // bit 5 //HIGHGLOBAL
// bit 6 RESERVED (always 0)
#define GET_I                   ((SR & 0x00000080)>>7)  // bit 7 //INTERRUPT-MODE
#define GET_FTE                 ((SR & 0x00001f00)>>8)  // bits 12 - 8  //Floating-Point Trap Enable
#define GET_FRM                 ((SR & 0x00006000)>>13) // bits 14 - 13 //Floating-Point Rounding Mode
#define GET_L                   ((SR & 0x00008000)>>15) // bit 15 //INTERRUPT-LOCK
#define GET_T                   ((SR & 0x00010000)>>16) // bit 16 //TRACE-MODE
#define GET_P                   ((SR & 0x00020000)>>17) // bit 17 //TRACE PENDING
#define GET_S                   ((SR & 0x00040000)>>18) // bit 18 //SUPERVISOR STATE
#define GET_ILC                 ((SR & 0x00180000)>>19) // bits 20 - 19 //INSTRUCTION-LENGTH
/* if FL is zero it is always interpreted as 16 */
#define GET_FL                  ((SR & 0x01e00000) ? ((SR & 0x01e00000)>>21) : 16) // bits 24 - 21 //FRAME LENGTH
#define GET_FP                  ((SR & 0xfe000000)>>25) // bits 31 - 25 //FRAME POINTER

#define SET_C(val)              (SR = (SR & ~0x00000001) | (val))
#define SET_Z(val)              (SR = (SR & ~0x00000002) | ((val) << 1))
#define SET_N(val)              (SR = (SR & ~0x00000004) | ((val) << 2))
#define SET_V(val)              (SR = (SR & ~0x00000008) | ((val) << 3))
#define SET_M(val)              (SR = (SR & ~0x00000010) | ((val) << 4))
#define SET_H(val)              (SR = (SR & ~0x00000020) | ((val) << 5))
#define SET_I(val)              (SR = (SR & ~0x00000080) | ((val) << 7))
#define SET_FTE(val)            (SR = (SR & ~0x00001f00) | ((val) << 8))
#define SET_FRM(val)            (SR = (SR & ~0x00006000) | ((val) << 13))
#define SET_L(val)              (SR = (SR & ~0x00008000) | ((val) << 15))
#define SET_T(val)              (SR = (SR & ~0x00010000) | ((val) << 16))
#define SET_P(val)              (SR = (SR & ~0x00020000) | ((val) << 17))
#define SET_S(val)              (SR = (SR & ~0x00040000) | ((val) << 18))
#define SET_ILC(val)            (SR = (SR & ~0x00180000) | ((val) << 19))
#define SET_FL(val)             (SR = (SR & ~0x01e00000) | ((val) << 21))
#define SET_FP(val)             (SR = (SR & ~0xfe000000) | ((val) << 25))

#define SET_PC(val)             PC = ((val) & 0xfffffffe) //PC(0) = 0
#define SET_SP(val)             SP = ((val) & 0xfffffffc) //SP(0) = SP(1) = 0
#define SET_UB(val)             UB = ((val) & 0xfffffffc) //UB(0) = UB(1) = 0

#define SET_LOW_SR(val)         (SR = (SR & 0xffff0000) | ((val) & 0x0000ffff)) // when SR is addressed, only low 16 bits can be changed


#define CHECK_C(x)              (SR = (SR & ~0x00000001) | (((x) & (((UINT64)1) << 32)) ? 1 : 0 ))
#define CHECK_VADD(x,y,z)       (SR = (SR & ~0x00000008) | ((((x) ^ (z)) & ((y) ^ (z)) & 0x80000000) ? 8: 0))
#define CHECK_VADD3(x,y,w,z)    (SR = (SR & ~0x00000008) | ((((x) ^ (z)) & ((y) ^ (z)) & ((w) ^ (z)) & 0x80000000) ? 8: 0))
#define CHECK_VSUB(x,y,z)       (SR = (SR & ~0x00000008) | ((((z) ^ (y)) & ((y) ^ (x)) & 0x80000000) ? 8: 0))


/* FER flags */
#define GET_ACCRUED             (FER & 0x0000001f) //bits  4 - 0 //Floating-Point Accrued Exceptions
#define GET_ACTUAL              (FER & 0x00001f00) //bits 12 - 8 //Floating-Point Actual  Exceptions
//other bits are reversed, in particular 7 - 5 for the operating system.
//the user program can only changes the above 2 flags


static UINT64 total_cycles() // for internal use only!! (timers, etc)
{
	return itotal_cycles + (UINT64)(n_cycles - m_icount);
}

static UINT32 compute_tr()
{
	UINT64 cycles_since_base = total_cycles() - m_tr_base_cycles;
	UINT64 clocks_since_base = cycles_since_base >> m_clock_scale;
	return m_tr_base_value + (clocks_since_base / m_tr_clocks_per_tick);
}

static void update_timer_prescale()
{
	UINT32 prevtr = compute_tr();
	TPR &= ~0x80000000;
	m_clock_scale = (TPR >> 26) & m_clock_scale_mask;
	m_clock_cycles_1 = 1 << m_clock_scale;
	m_clock_cycles_2 = 2 << m_clock_scale;
	m_clock_cycles_4 = 4 << m_clock_scale;
	m_clock_cycles_6 = 6 << m_clock_scale;
	m_tr_clocks_per_tick = ((TPR >> 16) & 0xff) + 2;
	m_tr_base_value = prevtr;
	m_tr_base_cycles = total_cycles();
}

static void timer_callback(INT32 param);

static void set_timer(INT32 cyc, INT32 param)
{
	timer_time = cyc;
	timer_param = param;
}

static void adjust_timer_interrupt()
{
	UINT64 cycles_since_base = total_cycles() - m_tr_base_cycles;
	UINT64 clocks_since_base = cycles_since_base >> m_clock_scale;
	UINT64 cycles_until_next_clock = cycles_since_base - (clocks_since_base << m_clock_scale);

	if (cycles_until_next_clock == 0)
		cycles_until_next_clock = (UINT64)(1 << m_clock_scale);

	/* special case: if we have a change pending, set a timer to fire then */
	if (TPR & 0x80000000)
	{
		UINT64 clocks_until_int = m_tr_clocks_per_tick - (clocks_since_base % m_tr_clocks_per_tick);
		UINT64 cycles_until_int = (clocks_until_int << m_clock_scale) + cycles_until_next_clock;
		set_timer(cycles_until_int + 1, 1);
//		m_timer->adjust(cycles_to_attotime(cycles_until_int + 1), 1); // iq_132
	}

	/* else if the timer interrupt is enabled, configure it to fire at the appropriate time */
	else if (!(FCR & 0x00800000))
	{
		UINT32 curtr = m_tr_base_value + (clocks_since_base / m_tr_clocks_per_tick);
		UINT32 delta = TCR - curtr;
		if (delta > 0x80000000)
		{
			if (!m_timer_int_pending) {
				set_timer(1, 0);
				//timer_callback(0);
			}
		}
		else
		{
			UINT64 clocks_until_int = mulu_32x32(delta, m_tr_clocks_per_tick);
			UINT64 cycles_until_int = (clocks_until_int << m_clock_scale) + cycles_until_next_clock;
			set_timer(cycles_until_int, 0);
		//	m_timer->adjust(cycles_to_attotime(cycles_until_int)); // iq_132
		}
	}

	/* otherwise, disable the timer */
	else
	{
		set_timer(-1, 0);
	}
}

static void timer_callback(INT32 param)
{
	int update = param;
	//bprintf(0, _T("--->timer(%d) @ %d\n"), param, itotal_cycles);
	/* update the values if necessary */
	if (update)
		update_timer_prescale();

	/* see if the timer is right for firing */
	if (!((compute_tr() - TCR) & 0x80000000))
		m_timer_int_pending = 1;

	/* adjust ourselves for the next time */
	else
		adjust_timer_interrupt();
}




static UINT32 get_global_register(UINT8 code)
{
/*
    if( code >= 16 )
    {
        switch( code )
        {
        case 16:
        case 17:
        case 28:
        case 29:
        case 30:
        case 31:
            DEBUG_PRINTF(("read _Reserved_ Global Register %d @ %08X\n",code,PC));
            break;

        case BCR_REGISTER:
            DEBUG_PRINTF(("read write-only BCR register @ %08X\n",PC));
            return 0;

        case TPR_REGISTER:
            DEBUG_PRINTF(("read write-only TPR register @ %08X\n",PC));
            return 0;

        case FCR_REGISTER:
            DEBUG_PRINTF(("read write-only FCR register @ %08X\n",PC));
            return 0;

        case MCR_REGISTER:
            DEBUG_PRINTF(("read write-only MCR register @ %08X\n",PC));
            return 0;
        }
    }
*/
	if (code == TR_REGISTER)
	{
		/* it is common to poll this in a loop */
		if (m_icount > m_tr_clocks_per_tick / 2)
			m_icount -= m_tr_clocks_per_tick / 2;
		return compute_tr();
	}
	return m_global_regs[code];
}

static void set_local_register(UINT8 code, UINT32 val)
{
	UINT8 new_code = (code + GET_FP) % 64;

	m_local_regs[new_code] = val;
}

static void set_global_register(UINT8 code, UINT32 val)
{
	//TODO: add correct FER set instruction

	if( code == PC_REGISTER )
	{
		SET_PC(val);
	}
	else if( (INT32)code == SR_REGISTER )
	{
		SET_LOW_SR(val); // only a RET instruction can change the full content of SR
		SR &= ~0x40; //reserved bit 6 always zero
		if (m_intblock < 1)
			m_intblock = 1;
	}
	else
	{
		UINT32 oldval = m_global_regs[code];
		if( code != ISR_REGISTER )
			m_global_regs[code] = val;
		else
			DEBUG_PRINTF(("Written to ISR register. PC = %08X\n", PC));

		//are these set only when privilege bit is set?
		if( code >= 16 )
		{
			switch( code )
			{
			case 18:
				SET_SP(val);
				break;

			case 19:
				SET_UB(val);
				break;
/*
            case ISR_REGISTER:
                DEBUG_PRINTF(("written %08X to read-only ISR register\n",val));
                break;

            case TCR_REGISTER:
//              DEBUG_PRINTF(("written %08X to TCR register\n",val));
                break;

            case 23:
//              DEBUG_PRINTF(("written %08X to TR register\n",val));
                break;

            case 24:
//              DEBUG_PRINTF(("written %08X to WCR register\n",val));
                break;

            case 16:
            case 17:
            case 28:
            case 29:
            case 30:
            case 31:
                DEBUG_PRINTF(("written %08X to _Reserved_ Global Register %d\n",val,code));
                break;

            case BCR_REGISTER:
                break;
*/
			case TR_REGISTER:
				m_tr_base_value = val;
				m_tr_base_cycles = total_cycles();
				adjust_timer_interrupt();
				break;

			case TPR_REGISTER:
				if (!(val & 0x80000000)) /* change immediately */
					update_timer_prescale();
				adjust_timer_interrupt();
				break;

			case TCR_REGISTER:
				if (oldval != val)
				{
					adjust_timer_interrupt();
					if (m_intblock < 1)
						m_intblock = 1;
				}
				break;

			case FCR_REGISTER:
				if ((oldval ^ val) & 0x00800000)
					adjust_timer_interrupt();
				if (m_intblock < 1)
					m_intblock = 1;
				break;

			case MCR_REGISTER:
				// bits 14..12 EntryTableMap
				hyperstone_set_trap_entry((val & 0x7000) >> 12);
				break;
			}
		}
	}
}

#define GET_ABS_L_REG(code)         m_local_regs[code]
#define SET_L_REG(code, val)        set_local_register(code, val)
#define SET_ABS_L_REG(code, val)    m_local_regs[code] = val
#define GET_G_REG(code)             get_global_register(code)
#define SET_G_REG(code, val)        set_global_register(code, val)

#define S_BIT                   ((OP & 0x100) >> 8)
#define N_BIT                   S_BIT
#define D_BIT                   ((OP & 0x200) >> 9)
#define N_VALUE                 ((N_BIT << 4) | (OP & 0x0f))
#define DST_CODE                ((OP & 0xf0) >> 4)
#define SRC_CODE                (OP & 0x0f)
#define SIGN_BIT(val)           ((val & 0x80000000) >> 31)

#define LOCAL  1

static const INT32 immediate_values[32] =
{
	0, 1, 2, 3, 4, 5, 6, 7,
	8, 9, 10, 11, 12, 13, 14, 15,
	16, 0, 0, 0, 32, 64, 128, (INT32)0x80000000,
	-8, -7, -6, -5, -4, -3, -2, -1
};

#define WRITE_ONLY_REGMASK  ((1 << BCR_REGISTER) | (1 << TPR_REGISTER) | (1 << FCR_REGISTER) | (1 << MCR_REGISTER))

#define decode_source(decode, local, hflag)                                         \
do                                                                                  \
{                                                                                   \
	if(local)                                                                       \
	{                                                                               \
		UINT8 code = (decode)->src;                                                 \
		(decode)->src_is_local = 1;                                                 \
		code = ((decode)->src + GET_FP) % 64; /* registers offset by frame pointer  */\
		SREG = m_local_regs[code];                                                  \
		code = ((decode)->src + 1 + GET_FP) % 64;                                   \
		SREGF = m_local_regs[code];                                                 \
	}                                                                               \
	else                                                                            \
	{                                                                               \
		(decode)->src_is_local = 0;                                                 \
																					\
		if (!hflag)                                                                 \
		{                                                                           \
			SREG = get_global_register((decode)->src);                              \
																					\
			/* bound safe */                                                        \
			if ((decode)->src != 15)                                                \
				SREGF = get_global_register((decode)->src + 1);                     \
		}                                                                           \
		else                                                                        \
		{                                                                           \
			(decode)->src += 16;                                                    \
																					\
			SREG = get_global_register((decode)->src);                              \
			if ((WRITE_ONLY_REGMASK >> (decode)->src) & 1)                          \
				SREG = 0; /* write-only registers */                                \
			else if ((decode)->src == ISR_REGISTER)                                 \
				DEBUG_PRINTF(("read src ISR. PC = %08X\n",PPC));                    \
																					\
			/* bound safe */                                                        \
			if ((decode)->src != 31)                                                \
				SREGF = get_global_register((decode)->src + 1);                     \
		}                                                                           \
	}                                                                               \
} while (0)

#define decode_dest(decode, local, hflag)                                           \
do                                                                                  \
{                                                                                   \
	if(local)                                                                       \
	{                                                                               \
		UINT8 code = (decode)->dst;                                                 \
		(decode)->dst_is_local = 1;                                                 \
		code = ((decode)->dst + GET_FP) % 64; /* registers offset by frame pointer */\
		DREG = m_local_regs[code];                                                  \
		code = ((decode)->dst + 1 + GET_FP) % 64;                                   \
		DREGF = m_local_regs[code];                                                 \
	}                                                                               \
	else                                                                            \
	{                                                                               \
		(decode)->dst_is_local = 0;                                                 \
																					\
		if (!hflag)                                                                 \
		{                                                                           \
			DREG = get_global_register((decode)->dst);                              \
																					\
			/* bound safe */                                                        \
			if ((decode)->dst != 15)                                                \
				DREGF = get_global_register((decode)->dst + 1);                     \
		}                                                                           \
		else                                                                        \
		{                                                                           \
			(decode)->dst += 16;                                                    \
																					\
			DREG = get_global_register((decode)->dst);                              \
			if( (decode)->dst == ISR_REGISTER )                                     \
				DEBUG_PRINTF(("read dst ISR. PC = %08X\n",PPC));                    \
																					\
			/* bound safe */                                                        \
			if ((decode)->dst != 31)                                                \
				DREGF = get_global_register((decode)->dst + 1);                     \
		}                                                                           \
	}                                                                               \
} while (0)

#define decode_RR(decode, dlocal, slocal)                                           \
do                                                                                  \
{                                                                                   \
	(decode)->src = SRC_CODE;                                                       \
	(decode)->dst = DST_CODE;                                                       \
	decode_source(decode, slocal, 0);                                               \
	decode_dest(decode, dlocal, 0);                                                 \
																					\
	if( (slocal) == (dlocal) && SRC_CODE == DST_CODE )                              \
		SAME_SRC_DST = 1;                                                           \
																					\
	if( (slocal) == LOCAL && (dlocal) == LOCAL )                                    \
	{                                                                               \
		if( SRC_CODE == ((DST_CODE + 1) % 64) )                                     \
			SAME_SRC_DSTF = 1;                                                      \
																					\
		if( ((SRC_CODE + 1) % 64) == DST_CODE )                                     \
			SAME_SRCF_DST = 1;                                                      \
	}                                                                               \
	else if( (slocal) == 0 && (dlocal) == 0 )                                       \
	{                                                                               \
		if( SRC_CODE == (DST_CODE + 1) )                                            \
			SAME_SRC_DSTF = 1;                                                      \
																					\
		if( (SRC_CODE + 1) == DST_CODE )                                            \
			SAME_SRCF_DST = 1;                                                      \
	}                                                                               \
} while (0)

#define decode_LL(decode)                                                           \
do                                                                                  \
{                                                                                   \
	(decode)->src = SRC_CODE;                                                       \
	(decode)->dst = DST_CODE;                                                       \
	decode_source(decode, LOCAL, 0);                                                \
	decode_dest(decode, LOCAL, 0);                                                  \
																					\
	if( SRC_CODE == DST_CODE )                                                      \
		SAME_SRC_DST = 1;                                                           \
																					\
	if( SRC_CODE == ((DST_CODE + 1) % 64) )                                         \
		SAME_SRC_DSTF = 1;                                                          \
} while (0)

#define decode_LR(decode, slocal)                                                   \
do                                                                                  \
{                                                                                   \
	(decode)->src = SRC_CODE;                                                       \
	(decode)->dst = DST_CODE;                                                       \
	decode_source(decode, slocal, 0);                                               \
	decode_dest(decode, LOCAL, 0);                                                  \
																					\
	if( ((SRC_CODE + 1) % 64) == DST_CODE && slocal == LOCAL )                      \
		SAME_SRCF_DST = 1;                                                          \
} while (0)

#define check_delay_PC()                                                            \
do                                                                                  \
{                                                                                   \
	/* if PC is used in a delay instruction, the delayed PC should be used */       \
	if( m_delay.delay_cmd == DELAY_EXECUTE )                                        \
	{                                                                               \
		PC = m_delay.delay_pc;                                                      \
		m_delay.delay_cmd = NO_DELAY;                                               \
	}                                                                               \
} while (0)

#define decode_immediate(decode, nbit)                                              \
do                                                                                  \
{                                                                                   \
	if (!nbit)                                                                      \
		EXTRA_U = immediate_values[OP & 0x0f];                                      \
	else                                                                            \
		switch( OP & 0x0f )                                                         \
		{                                                                           \
			default:                                                                \
				EXTRA_U = immediate_values[0x10 + (OP & 0x0f)];                     \
				break;                                                              \
																					\
			case 1:                                                                 \
				m_instruction_length = 3;                                           \
				EXTRA_U = (READ_OP(PC) << 16) | READ_OP(PC + 2);                    \
				PC += 4;                                                            \
				break;                                                              \
																					\
			case 2:                                                                 \
				m_instruction_length = 2;                                           \
				EXTRA_U = READ_OP(PC);                                              \
				PC += 2;                                                            \
				break;                                                              \
																					\
			case 3:                                                                 \
				m_instruction_length = 2;                                           \
				EXTRA_U = 0xffff0000 | READ_OP(PC);                                 \
				PC += 2;                                                            \
				break;                                                              \
		}                                                                           \
} while (0)

#define decode_const(decode)                                                        \
do                                                                                  \
{                                                                                   \
	UINT16 imm_1 = READ_OP(PC);                                                     \
																					\
	PC += 2;                                                                        \
	m_instruction_length = 2;                                                       \
																					\
	if( E_BIT(imm_1) )                                                              \
	{                                                                               \
		UINT16 imm_2 = READ_OP(PC);                                                 \
																					\
		PC += 2;                                                                    \
		m_instruction_length = 3;                                                   \
																					\
		EXTRA_S = imm_2;                                                            \
		EXTRA_S |= ((imm_1 & 0x3fff) << 16);                                        \
																					\
		if( S_BIT_CONST(imm_1) )                                                    \
		{                                                                           \
			EXTRA_S |= 0xc0000000;                                                  \
		}                                                                           \
	}                                                                               \
	else                                                                            \
	{                                                                               \
		EXTRA_S = imm_1 & 0x3fff;                                                   \
																					\
		if( S_BIT_CONST(imm_1) )                                                    \
		{                                                                           \
			EXTRA_S |= 0xffffc000;                                                  \
		}                                                                           \
	}                                                                               \
} while (0)

#define decode_pcrel(decode)                                                        \
do                                                                                  \
{                                                                                   \
	if( OP & 0x80 )                                                                 \
	{                                                                               \
		UINT16 next = READ_OP(PC);                                                  \
																					\
		PC += 2;                                                                    \
		m_instruction_length = 2;                                                   \
																					\
		EXTRA_S = (OP & 0x7f) << 16;                                                \
		EXTRA_S |= (next & 0xfffe);                                                 \
																					\
		if( next & 1 )                                                              \
			EXTRA_S |= 0xff800000;                                                  \
	}                                                                               \
	else                                                                            \
	{                                                                               \
		EXTRA_S = OP & 0x7e;                                                        \
																					\
		if( OP & 1 )                                                                \
			EXTRA_S |= 0xffffff80;                                                  \
	}                                                                               \
} while (0)

#define decode_dis(decode)                                                          \
do                                                                                  \
{                                                                                   \
	UINT16 next_1 = READ_OP(PC);                                                    \
																					\
	PC += 2;                                                                        \
	m_instruction_length = 2;                                                       \
																					\
	(decode)->sub_type = DD(next_1);                                                \
																					\
	if( E_BIT(next_1) )                                                             \
	{                                                                               \
		UINT16 next_2 = READ_OP(PC);                                                \
																					\
		PC += 2;                                                                    \
		m_instruction_length = 3;                                                   \
																					\
		EXTRA_S = next_2;                                                           \
		EXTRA_S |= ((next_1 & 0xfff) << 16);                                        \
																					\
		if( S_BIT_CONST(next_1) )                                                   \
		{                                                                           \
			EXTRA_S |= 0xf0000000;                                                  \
		}                                                                           \
	}                                                                               \
	else                                                                            \
	{                                                                               \
		EXTRA_S = next_1 & 0xfff;                                                   \
																					\
		if( S_BIT_CONST(next_1) )                                                   \
		{                                                                           \
			EXTRA_S |= 0xfffff000;                                                  \
		}                                                                           \
	}                                                                               \
} while (0)

#define decode_lim(decode)                                                          \
do                                                                                  \
{                                                                                   \
	UINT32 next = READ_OP(PC);                                                      \
	PC += 2;                                                                        \
	m_instruction_length = 2;                                                       \
																					\
	(decode)->sub_type = X_CODE(next);                                              \
																					\
	if( E_BIT(next) )                                                               \
	{                                                                               \
		EXTRA_U = ((next & 0xfff) << 16) | READ_OP(PC);                             \
		PC += 2;                                                                    \
		m_instruction_length = 3;                                                   \
	}                                                                               \
	else                                                                            \
	{                                                                               \
		EXTRA_U = next & 0xfff;                                                     \
	}                                                                               \
} while (0)

#define RRdecode(decode, dlocal, slocal)                                            \
do                                                                                  \
{                                                                                   \
	check_delay_PC();                                                               \
	decode_RR(decode, dlocal, slocal);                                              \
} while (0)

#define RRlimdecode(decode, dlocal, slocal)                                         \
do                                                                                  \
{                                                                                   \
	decode_lim(decode);                                                             \
	check_delay_PC();                                                               \
	decode_RR(decode, dlocal, slocal);                                              \
} while (0)

#define RRconstdecode(decode, dlocal, slocal)                                       \
do                                                                                  \
{                                                                                   \
	decode_const(decode);                                                           \
	check_delay_PC();                                                               \
	decode_RR(decode, dlocal, slocal);                                              \
} while (0)

#define RRdisdecode(decode, dlocal, slocal)                                         \
do                                                                                  \
{                                                                                   \
	decode_dis(decode);                                                             \
	check_delay_PC();                                                               \
	decode_RR(decode, dlocal, slocal);                                              \
} while (0)

#define RRdecodewithHflag(decode, dlocal, slocal)                                   \
do                                                                                  \
{                                                                                   \
	check_delay_PC();                                                               \
	(decode)->src = SRC_CODE;                                                       \
	(decode)->dst = DST_CODE;                                                       \
	decode_source(decode, slocal, GET_H);                                           \
	decode_dest(decode, dlocal, GET_H);                                             \
																					\
	if(GET_H)                                                                       \
		if(slocal == 0 && dlocal == 0)                                              \
			DEBUG_PRINTF(("MOV with hflag and 2 GRegs! PC = %08X\n",PPC));          \
} while (0)

#define Rimmdecode(decode, dlocal, nbit)                                            \
do                                                                                  \
{                                                                                   \
	decode_immediate(decode, nbit);                                                 \
	check_delay_PC();                                                               \
	(decode)->dst = DST_CODE;                                                       \
	decode_dest(decode, dlocal, 0);                                                 \
} while (0)

#define Rndecode(decode, dlocal)                                                    \
do                                                                                  \
{                                                                                   \
	check_delay_PC();                                                               \
	(decode)->dst = DST_CODE;                                                       \
	decode_dest(decode, dlocal, 0);                                                 \
} while (0)

#define RimmdecodewithHflag(decode, dlocal, nbit)                                   \
do                                                                                  \
{                                                                                   \
	decode_immediate(decode, nbit);                                                 \
	check_delay_PC();                                                               \
	(decode)->dst = DST_CODE;                                                       \
	decode_dest(decode, dlocal, GET_H);                                             \
} while (0)

#define Lndecode(decode)                                                            \
do                                                                                  \
{                                                                                   \
	check_delay_PC();                                                               \
	(decode)->dst = DST_CODE;                                                       \
	decode_dest(decode, LOCAL, 0);                                                  \
} while (0)

#define LLdecode(decode)                                                            \
do                                                                                  \
{                                                                                   \
	check_delay_PC();                                                               \
	decode_LL(decode);                                                              \
} while (0)

#define LLextdecode(decode)                                                         \
do                                                                                  \
{                                                                                   \
	m_instruction_length = 2;                                                       \
	EXTRA_U = READ_OP(PC);                                                          \
	PC += 2;                                                                        \
	check_delay_PC();                                                               \
	decode_LL(decode);                                                              \
} while (0)

#define LRdecode(decode, slocal)                                                    \
do                                                                                  \
{                                                                                   \
	check_delay_PC();                                                               \
	decode_LR(decode, slocal);                                                      \
} while (0)

#define LRconstdecode(decode, slocal)                                               \
do                                                                                  \
{                                                                                   \
	decode_const(decode);                                                           \
	check_delay_PC();                                                               \
	decode_LR(decode, slocal);                                                      \
} while (0)

#define PCreldecode(decode)                                                         \
do                                                                                  \
{                                                                                   \
	decode_pcrel(decode);                                                           \
	check_delay_PC();                                                               \
} while (0)

#define PCadrdecode(decode)                                                         \
do                                                                                  \
{                                                                                   \
	check_delay_PC();                                                               \
} while (0)

#define no_decode(decode)                                                           \
do                                                                                  \
{                                                                                   \
} while (0)


static void execute_br(struct regs_decode *decode)
{
	PPC = PC;
	PC += EXTRA_S;
	SET_M(0);

	m_icount -= m_clock_cycles_2;
}

static void execute_dbr(struct regs_decode *decode)
{
	m_delay.delay_cmd = DELAY_EXECUTE;
	m_delay.delay_pc  = PC + EXTRA_S;

	m_intblock = 3;
}


static void execute_trap(UINT32 addr)
{
	UINT8 reg;
	UINT32 oldSR;
	reg = GET_FP + GET_FL;

	SET_ILC(m_instruction_length & 3);

	oldSR = SR;

	SET_FL(6);
	SET_FP(reg);

	SET_L_REG(0, (PC & 0xfffffffe) | GET_S);
	SET_L_REG(1, oldSR);

	SET_M(0);
	SET_T(0);
	SET_L(1);
	SET_S(1);

	PPC = PC;
	PC = addr;

	m_icount -= m_clock_cycles_2;
}


static void execute_int(UINT32 addr)
{
	UINT8 reg;
	UINT32 oldSR;
	reg = GET_FP + GET_FL;

	SET_ILC(m_instruction_length & 3);

	oldSR = SR;

	SET_FL(2);
	SET_FP(reg);

	SET_L_REG(0, (PC & 0xfffffffe) | GET_S);
	SET_L_REG(1, oldSR);

	SET_M(0);
	SET_T(0);
	SET_L(1);
	SET_S(1);
	SET_I(1);

	PPC = PC;
	PC = addr;

	m_icount -= m_clock_cycles_2;
}

/* TODO: mask Parity Error and Extended Overflow exceptions */
static void execute_exception(UINT32 addr)
{
	UINT8 reg;
	UINT32 oldSR;
	reg = GET_FP + GET_FL;

	SET_ILC(m_instruction_length & 3);

	oldSR = SR;

	SET_FP(reg);
	SET_FL(2);

	SET_L_REG(0, (PC & 0xfffffffe) | GET_S);
	SET_L_REG(1, oldSR);

	SET_M(0);
	SET_T(0);
	SET_L(1);
	SET_S(1);

	PPC = PC;
	PC = addr;

	DEBUG_PRINTF(("EXCEPTION! PPC = %08X PC = %08X\n",PPC-2,PC-2));
	m_icount -= m_clock_cycles_2;
}

static void execute_software(struct regs_decode *decode)
{
	UINT8 reg;
	UINT32 oldSR;
	UINT32 addr;
	UINT32 stack_of_dst;

	SET_ILC(1);

	addr = get_emu_code_addr((OP & 0xff00) >> 8);
	reg = GET_FP + GET_FL;

	//since it's sure the register is in the register part of the stack,
	//set the stack address to a value above the highest address
	//that can be set by a following frame instruction
	stack_of_dst = (SP & ~0xff) + 64*4 + (((GET_FP + decode->dst) % 64) * 4); //converted to 32bits offset

	oldSR = SR;

	SET_FL(6);
	SET_FP(reg);

	SET_L_REG(0, stack_of_dst);
	SET_L_REG(1, SREG);
	SET_L_REG(2, SREGF);
	SET_L_REG(3, (PC & 0xfffffffe) | GET_S);
	SET_L_REG(4, oldSR);

	SET_M(0);
	SET_T(0);
	SET_L(1);

	PPC = PC;
	PC = addr;
}


/*
    IRQ lines :
        0 - IO2     (trap 48)
        1 - IO1     (trap 49)
        2 - INT4    (trap 50)
        3 - INT3    (trap 51)
        4 - INT2    (trap 52)
        5 - INT1    (trap 53)
        6 - IO3     (trap 54)
        7 - TIMER   (trap 55)
*/

#define INT1_LINE_STATE     ((ISR >> 0) & 1)
#define INT2_LINE_STATE     ((ISR >> 1) & 1)
#define INT3_LINE_STATE     ((ISR >> 2) & 1)
#define INT4_LINE_STATE     ((ISR >> 3) & 1)
#define IO1_LINE_STATE      ((ISR >> 4) & 1)
#define IO2_LINE_STATE      ((ISR >> 5) & 1)
#define IO3_LINE_STATE      ((ISR >> 6) & 1)

static void execute_set_input(int inputnum, int state)
{
	if (state) {
		m_hold_irq = (state & 2) ? (0x1000 | inputnum) : 0;
		ISR |= 1 << inputnum;
	} else {
		ISR &= ~(1 << inputnum);
	}
}

static void standard_irq_callback(INT32 line)
{
	if (m_hold_irq && (m_hold_irq & 0xff) == line) {
		m_hold_irq = 0;
		execute_set_input(line, 0);
	}
}

INT32 E132XSInterruptActive()
{
	if ((FCR & (1 << 29)) == 0) return 1;
	return 0;
}

UINT32 E132XSGetPC(INT32)
{
	return PC;
}

static void check_interrupts()
{
	/* Interrupt-Lock flag isn't set */
	if (GET_L || m_intblock > 0)
		return;

	/* quick exit if nothing */
	if (!m_timer_int_pending && (ISR & 0x7f) == 0)
		return;

	/* IO3 is priority 5; state is in bit 6 of ISR; FCR bit 10 enables input and FCR bit 8 inhibits interrupt */
	if (IO3_LINE_STATE && (FCR & 0x00000500) == 0x00000400)
	{
		execute_int(get_trap_addr(TRAPNO_IO3));
		standard_irq_callback(IRQ_IO3);
		return;
	}

	/* timer int might be priority 6 if FCR bits 20-21 == 3; FCR bit 23 inhibits interrupt */
	if (m_timer_int_pending && (FCR & 0x00b00000) == 0x00300000)
	{
		m_timer_int_pending = 0;
		execute_int(get_trap_addr(TRAPNO_TIMER));
		return;
	}

	/* INT1 is priority 7; state is in bit 0 of ISR; FCR bit 28 inhibits interrupt */
	if (INT1_LINE_STATE && (FCR & 0x10000000) == 0x00000000)
	{
		execute_int(get_trap_addr(TRAPNO_INT1));
		standard_irq_callback(IRQ_INT1);
		return;
	}

	/* timer int might be priority 8 if FCR bits 20-21 == 2; FCR bit 23 inhibits interrupt */
	if (m_timer_int_pending && (FCR & 0x00b00000) == 0x00200000)
	{
		m_timer_int_pending = 0;
		execute_int(get_trap_addr(TRAPNO_TIMER));
		return;
	}

	/* INT2 is priority 9; state is in bit 1 of ISR; FCR bit 29 inhibits interrupt */
	if (INT2_LINE_STATE && (FCR & 0x20000000) == 0x00000000)
	{
		execute_int(get_trap_addr(TRAPNO_INT2));
		standard_irq_callback(IRQ_INT2);
		return;
	}

	/* timer int might be priority 10 if FCR bits 20-21 == 1; FCR bit 23 inhibits interrupt */
	if (m_timer_int_pending && (FCR & 0x00b00000) == 0x00100000)
	{
		m_timer_int_pending = 0;
		execute_int(get_trap_addr(TRAPNO_TIMER));
		return;
	}

	/* INT3 is priority 11; state is in bit 2 of ISR; FCR bit 30 inhibits interrupt */
	if (INT3_LINE_STATE && (FCR & 0x40000000) == 0x00000000)
	{
		execute_int(get_trap_addr(TRAPNO_INT3));
		standard_irq_callback(IRQ_INT3);
		return;
	}

	/* timer int might be priority 12 if FCR bits 20-21 == 0; FCR bit 23 inhibits interrupt */
	if (m_timer_int_pending && (FCR & 0x00b00000) == 0x00000000)
	{
		m_timer_int_pending = 0;
		execute_int(get_trap_addr(TRAPNO_TIMER));
		return;
	}

	/* INT4 is priority 13; state is in bit 3 of ISR; FCR bit 31 inhibits interrupt */
	if (INT4_LINE_STATE && (FCR & 0x80000000) == 0x00000000)
	{
		execute_int(get_trap_addr(TRAPNO_INT4));
		standard_irq_callback(IRQ_INT4);
		return;
	}

	/* IO1 is priority 14; state is in bit 4 of ISR; FCR bit 2 enables input and FCR bit 0 inhibits interrupt */
	if (IO1_LINE_STATE && (FCR & 0x00000005) == 0x00000004)
	{
		execute_int(get_trap_addr(TRAPNO_IO1));
		standard_irq_callback(IRQ_IO1);
		return;
	}

	/* IO2 is priority 15; state is in bit 5 of ISR; FCR bit 6 enables input and FCR bit 4 inhibits interrupt */
	if (IO2_LINE_STATE && (FCR & 0x00000050) == 0x00000040)
	{
		execute_int(get_trap_addr(TRAPNO_IO2));
		standard_irq_callback(IRQ_IO2);
		return;
	}
}


//-------------------------------------------------
//  memory_space_config - return the configuration
//  of the specified address space, or NULL if
//  the space doesn't exist
//-------------------------------------------------

static void hyperstone_chk(struct regs_decode *decode)
{
	UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);

	if( SRC_IS_SR )
	{
		if( DREG == 0 )
			execute_exception(addr);
	}
	else
	{
		if( SRC_IS_PC )
		{
			if( DREG >= SREG )
				execute_exception(addr);
		}
		else
		{
			if( DREG > SREG )
				execute_exception(addr);
		}
	}

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_movd(struct regs_decode *decode)
{
	if( DST_IS_PC ) // Rd denotes PC
	{
		// RET instruction

		UINT8 old_s, old_l;
		INT8 difference; // really it's 7 bits

		if( SRC_IS_PC || SRC_IS_SR )
		{
			DEBUG_PRINTF(("Denoted PC or SR in RET instruction. PC = %08X\n", PC));
		}
		else
		{
			old_s = GET_S;
			old_l = GET_L;
			PPC = PC;

			SET_PC(SREG);
			SR = (SREGF & 0xffe00000) | ((SREG & 0x01) << 18 ) | (SREGF & 0x3ffff);
			if (m_intblock < 1)
				m_intblock = 1;

			m_instruction_length = 0; // undefined

			if( (!old_s && GET_S) || (!GET_S && !old_l && GET_L))
			{
				UINT32 addr = get_trap_addr(TRAPNO_PRIVILEGE_ERROR);
				execute_exception(addr);
			}

			difference = GET_FP - ((SP & 0x1fc) >> 2);

			/* convert to 8 bits */
			if(difference > 63)
				difference = (INT8)(difference|0x80);
			else if( difference < -64 )
				difference = difference & 0x7f;

			if( difference < 0 ) //else it's finished
			{
				do
				{
					SP -= 4;
					SET_ABS_L_REG(((SP & 0xfc) >> 2), READ_W(SP));
					difference++;

				} while(difference != 0);
			}
		}

		//TODO: no 1!
		m_icount -= m_clock_cycles_1;
	}
	else if( SRC_IS_SR ) // Rd doesn't denote PC and Rs denotes SR
	{
		SET_DREG(0);
		SET_DREGF(0);
		SET_Z(1);
		SET_N(0);

		m_icount -= m_clock_cycles_2;
	}
	else // Rd doesn't denote PC and Rs doesn't denote SR
	{
		UINT64 tmp;

		SET_DREG(SREG);
		SET_DREGF(SREGF);

		tmp = CONCAT_64(SREG, SREGF);
		SET_Z( tmp == 0 ? 1 : 0 );
		SET_N( SIGN_BIT(SREG) );

		m_icount -= m_clock_cycles_2;
	}
}

static void hyperstone_divu(struct regs_decode *decode)
{
	if( SAME_SRC_DST || SAME_SRC_DSTF )
	{
		DEBUG_PRINTF(("Denoted the same register code in hyperstone_divu instruction. PC = %08X\n", PC));
	}
	else
	{
		if( SRC_IS_PC || SRC_IS_SR )
		{
			DEBUG_PRINTF(("Denoted PC or SR as source register in hyperstone_divu instruction. PC = %08X\n", PC));
		}
		else
		{
			UINT64 dividend;

			dividend = CONCAT_64(DREG, DREGF);

			if( SREG == 0 )
			{
				//Rd//Rdf -> undefined
				//Z -> undefined
				//N -> undefined
				UINT32 addr;
				SET_V(1);
				addr = get_trap_addr(TRAPNO_RANGE_ERROR);
				execute_exception(addr);
			}
			else
			{
				UINT32 quotient, remainder;

				/* TODO: add quotient overflow */
				quotient = dividend / SREG;
				remainder = dividend % SREG;

				SET_DREG(remainder);
				SET_DREGF(quotient);

				SET_Z( quotient == 0 ? 1 : 0 );
				SET_N( SIGN_BIT(quotient) );
				SET_V(0);
			}
		}
	}

	m_icount -= 36 << m_clock_scale;
}

static void hyperstone_divs(struct regs_decode *decode)
{
	if( SAME_SRC_DST || SAME_SRC_DSTF )
	{
		DEBUG_PRINTF(("Denoted the same register code in hyperstone_divs instruction. PC = %08X\n", PC));
	}
	else
	{
		if( SRC_IS_PC || SRC_IS_SR )
		{
			DEBUG_PRINTF(("Denoted PC or SR as source register in hyperstone_divs instruction. PC = %08X\n", PC));
		}
		else
		{
			INT64 dividend;

			dividend = (INT64) CONCAT_64(DREG, DREGF);

			if( SREG == 0 || (DREG & 0x80000000) )
			{
				//Rd//Rdf -> undefined
				//Z -> undefined
				//N -> undefined
				UINT32 addr;
				SET_V(1);
				addr = get_trap_addr(TRAPNO_RANGE_ERROR);
				execute_exception(addr);
			}
			else
			{
				INT32 quotient, remainder;

				/* TODO: add quotient overflow */
				quotient = dividend / ((INT32)(SREG));
				remainder = dividend % ((INT32)(SREG));

				SET_DREG(remainder);
				SET_DREGF(quotient);

				SET_Z( quotient == 0 ? 1 : 0 );
				SET_N( SIGN_BIT(quotient) );
				SET_V(0);
			}
		}
	}

	m_icount -= 36 << m_clock_scale;
}

static void hyperstone_xm(struct regs_decode *decode)
{
	if( SRC_IS_SR || DST_IS_SR || DST_IS_PC )
	{
		DEBUG_PRINTF(("Denoted PC or SR in hyperstone_xm. PC = %08X\n", PC));
	}
	else
	{
		switch( decode->sub_type ) // x_code
		{
			case 0:
			case 1:
			case 2:
			case 3:
				if( !SRC_IS_PC && (SREG > EXTRA_U) )
				{
					UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);
					execute_exception(addr);
				}
				else if( SRC_IS_PC && (SREG >= EXTRA_U) )
				{
					UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);
					execute_exception(addr);
				}
				else
				{
					SREG <<= decode->sub_type;
				}

				break;

			case 4:
			case 5:
			case 6:
			case 7:
				decode->sub_type -= 4;
				SREG <<= decode->sub_type;

				break;
		}

		SET_DREG(SREG);
	}

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_mask(struct regs_decode *decode)
{
	DREG = SREG & EXTRA_U;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_sum(struct regs_decode *decode)
{
	UINT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = (UINT64)(SREG) + (UINT64)(EXTRA_U);
	CHECK_C(tmp);
	CHECK_VADD(SREG,EXTRA_U,tmp);

	DREG = SREG + EXTRA_U;

	SET_DREG(DREG);

	if( DST_IS_PC )
		SET_M(0);

	SET_Z( DREG == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(DREG) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_sums(struct regs_decode *decode)
{
	INT32 res;
	INT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = (INT64)((INT32)(SREG)) + (INT64)(EXTRA_S);
	CHECK_VADD(SREG,EXTRA_S,tmp);

//#if SETCARRYS
//  CHECK_C(tmp);
//#endif

	res = (INT32)(SREG) + EXTRA_S;

	SET_DREG(res);

	SET_Z( res == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(res) );

	m_icount -= m_clock_cycles_1;

	if( GET_V && !SRC_IS_SR )
	{
		UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);
		execute_exception(addr);
	}
}

static void hyperstone_cmp(struct regs_decode *decode)
{
	UINT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	if( DREG == SREG )
		SET_Z(1);
	else
		SET_Z(0);

	if( (INT32) DREG < (INT32) SREG )
		SET_N(1);
	else
		SET_N(0);

	tmp = (UINT64)(DREG) - (UINT64)(SREG);
	CHECK_VSUB(SREG,DREG,tmp);

	if( DREG < SREG )
		SET_C(1);
	else
		SET_C(0);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_mov(struct regs_decode *decode)
{
	if( !GET_S && decode->dst >= 16 )
	{
		UINT32 addr = get_trap_addr(TRAPNO_PRIVILEGE_ERROR);
		execute_exception(addr);
	}

	SET_DREG(SREG);

	if( DST_IS_PC )
		SET_M(0);

	SET_Z( SREG == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(SREG) );

	m_icount -= m_clock_cycles_1;
}


static void hyperstone_add(struct regs_decode *decode)
{
	UINT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = (UINT64)(SREG) + (UINT64)(DREG);
	CHECK_C(tmp);
	CHECK_VADD(SREG,DREG,tmp);

	DREG = SREG + DREG;
	SET_DREG(DREG);

	if( DST_IS_PC )
		SET_M(0);

	SET_Z( DREG == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(DREG) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_adds(struct regs_decode *decode)
{
	INT32 res;
	INT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = (INT64)((INT32)(SREG)) + (INT64)((INT32)(DREG));

	CHECK_VADD(SREG,DREG,tmp);

//#if SETCARRYS
//  CHECK_C(tmp);
//#endif

	res = (INT32)(SREG) + (INT32)(DREG);

	SET_DREG(res);
	SET_Z( res == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(res) );

	m_icount -= m_clock_cycles_1;

	if( GET_V )
	{
		UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);
		execute_exception(addr);
	}
}

static void hyperstone_cmpb(struct regs_decode *decode)
{
	SET_Z( (DREG & SREG) == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_andn(struct regs_decode *decode)
{
	DREG = DREG & ~SREG;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_or(struct regs_decode *decode)
{
	DREG = DREG | SREG;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_xor(struct regs_decode *decode)
{
	DREG = DREG ^ SREG;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_subc(struct regs_decode *decode)
{
	UINT64 tmp;

	if( SRC_IS_SR )
	{
		tmp = (UINT64)(DREG) - (UINT64)(GET_C);
		CHECK_VSUB(GET_C,DREG,tmp);
	}
	else
	{
		tmp = (UINT64)(DREG) - ((UINT64)(SREG) + (UINT64)(GET_C));
		//CHECK!
		CHECK_VSUB(SREG + GET_C,DREG,tmp);
	}


	if( SRC_IS_SR )
	{
		DREG = DREG - GET_C;
	}
	else
	{
		DREG = DREG - (SREG + GET_C);
	}

	CHECK_C(tmp);

	SET_DREG(DREG);

	SET_Z( GET_Z & (DREG == 0 ? 1 : 0) );
	SET_N( SIGN_BIT(DREG) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_not(struct regs_decode *decode)
{
	SET_DREG(~SREG);
	SET_Z( ~SREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_sub(struct regs_decode *decode)
{
	UINT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = (UINT64)(DREG) - (UINT64)(SREG);
	CHECK_C(tmp);
	CHECK_VSUB(SREG,DREG,tmp);

	DREG = DREG - SREG;
	SET_DREG(DREG);

	if( DST_IS_PC )
		SET_M(0);

	SET_Z( DREG == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(DREG) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_subs(struct regs_decode *decode)
{
	INT32 res;
	INT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = (INT64)((INT32)(DREG)) - (INT64)((INT32)(SREG));

//#ifdef SETCARRYS
//  CHECK_C(tmp);
//#endif

	CHECK_VSUB(SREG,DREG,tmp);

	res = (INT32)(DREG) - (INT32)(SREG);

	SET_DREG(res);

	SET_Z( res == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(res) );

	m_icount -= m_clock_cycles_1;

	if( GET_V )
	{
		UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);
		execute_exception(addr);
	}
}

static void hyperstone_addc(struct regs_decode *decode)
{
	UINT64 tmp;

	if( SRC_IS_SR )
	{
		tmp = (UINT64)(DREG) + (UINT64)(GET_C);
		CHECK_VADD(DREG,GET_C,tmp);
	}
	else
	{
		tmp = (UINT64)(SREG) + (UINT64)(DREG) + (UINT64)(GET_C);

		//CHECK!
		//CHECK_VADD1: V = (DREG == 0x7FFF) && (C == 1);
		//OVERFLOW = CHECK_VADD1(DREG, C, DREG+C) | CHECK_VADD(SREG, DREG+C, SREG+DREG+C)
		/* check if DREG + GET_C overflows */
//      if( (DREG == 0x7FFFFFFF) && (GET_C == 1) )
//          SET_V(1);
//      else
//          CHECK_VADD(SREG,DREG + GET_C,tmp);

		CHECK_VADD3(SREG,DREG,GET_C,tmp);
	}



	if( SRC_IS_SR )
		DREG = DREG + GET_C;
	else
		DREG = SREG + DREG + GET_C;

	CHECK_C(tmp);

	SET_DREG(DREG);
	SET_Z( GET_Z & (DREG == 0 ? 1 : 0) );
	SET_N( SIGN_BIT(DREG) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_and(struct regs_decode *decode)
{
	DREG = DREG & SREG;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_neg(struct regs_decode *decode)
{
	UINT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = -(UINT64)(SREG);
	CHECK_C(tmp);
	CHECK_VSUB(SREG,0,tmp);

	DREG = -SREG;

	SET_DREG(DREG);

	SET_Z( DREG == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(DREG) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_negs(struct regs_decode *decode)
{
	INT32 res;
	INT64 tmp;

	if( SRC_IS_SR )
		SREG = GET_C;

	tmp = -(INT64)((INT32)(SREG));
	CHECK_VSUB(SREG,0,tmp);

//#if SETCARRYS
//  CHECK_C(tmp);
//#endif

	res = -(INT32)(SREG);

	SET_DREG(res);

	SET_Z( res == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(res) );


	m_icount -= m_clock_cycles_1;

	if( GET_V && !SRC_IS_SR ) //trap doesn't occur when source is SR
	{
		UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);
		execute_exception(addr);
	}
}

static void hyperstone_cmpi(struct regs_decode *decode)
{
	UINT64 tmp;

	tmp = (UINT64)(DREG) - (UINT64)(EXTRA_U);
	CHECK_VSUB(EXTRA_U,DREG,tmp);

	if( DREG == EXTRA_U )
		SET_Z(1);
	else
		SET_Z(0);

	if( (INT32) DREG < (INT32) EXTRA_U )
		SET_N(1);
	else
		SET_N(0);

	if( DREG < EXTRA_U )
		SET_C(1);
	else
		SET_C(0);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_movi(struct regs_decode *decode)
{
	if( !GET_S && decode->dst >= 16 )
	{
		UINT32 addr = get_trap_addr(TRAPNO_PRIVILEGE_ERROR);
		execute_exception(addr);
	}

	SET_DREG(EXTRA_U);

	if( DST_IS_PC )
		SET_M(0);

	SET_Z( EXTRA_U == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(EXTRA_U) );

#if MISSIONCRAFT_FLAGS
	SET_V(0); // or V undefined ?
#endif

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_addi(struct regs_decode *decode)
{
	UINT32 imm;
	UINT64 tmp;

	if( N_VALUE )
		imm = EXTRA_U;
	else
		imm = GET_C & ((GET_Z == 0 ? 1 : 0) | (DREG & 0x01));


	tmp = (UINT64)(imm) + (UINT64)(DREG);
	CHECK_C(tmp);
	CHECK_VADD(imm,DREG,tmp);

	DREG = imm + DREG;
	SET_DREG(DREG);

	if( DST_IS_PC )
		SET_M(0);

	SET_Z( DREG == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(DREG) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_addsi(struct regs_decode *decode)
{
	INT32 imm, res;
	INT64 tmp;

	if( N_VALUE )
		imm = EXTRA_S;
	else
		imm = GET_C & ((GET_Z == 0 ? 1 : 0) | (DREG & 0x01));

	tmp = (INT64)(imm) + (INT64)((INT32)(DREG));
	CHECK_VADD(imm,DREG,tmp);

//#if SETCARRYS
//  CHECK_C(tmp);
//#endif

	res = imm + (INT32)(DREG);

	SET_DREG(res);

	SET_Z( res == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(res) );

	m_icount -= m_clock_cycles_1;

	if( GET_V )
	{
		UINT32 addr = get_trap_addr(TRAPNO_RANGE_ERROR);
		execute_exception(addr);
	}
}

static void hyperstone_cmpbi(struct regs_decode *decode)
{
	UINT32 imm;

	if( N_VALUE )
	{
		if( N_VALUE == 31 )
		{
			imm = 0x7fffffff; // bit 31 = 0, others = 1
		}
		else
		{
			imm = EXTRA_U;
		}

		SET_Z( (DREG & imm) == 0 ? 1 : 0 );
	}
	else
	{
		if( (DREG & 0xff000000) == 0 || (DREG & 0x00ff0000) == 0 ||
			(DREG & 0x0000ff00) == 0 || (DREG & 0x000000ff) == 0 )
			SET_Z(1);
		else
			SET_Z(0);
	}

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_andni(struct regs_decode *decode)
{
	UINT32 imm;

	if( N_VALUE == 31 )
		imm = 0x7fffffff; // bit 31 = 0, others = 1
	else
		imm = EXTRA_U;

	DREG = DREG & ~imm;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_ori(struct regs_decode *decode)
{
	DREG = DREG | EXTRA_U;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_xori(struct regs_decode *decode)
{
	DREG = DREG ^ EXTRA_U;

	SET_DREG(DREG);
	SET_Z( DREG == 0 ? 1 : 0 );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_shrdi(struct regs_decode *decode)
{
	UINT32 low_order, high_order;
	UINT64 val;

	high_order = DREG;
	low_order  = DREGF;

	val = CONCAT_64(high_order, low_order);

	if( N_VALUE )
		SET_C((val >> (N_VALUE - 1)) & 1);
	else
		SET_C(0);

	val >>= N_VALUE;

	high_order = EXTRACT_64HI(val);
	low_order  = EXTRACT_64LO(val);

	SET_DREG(high_order);
	SET_DREGF(low_order);
	SET_Z( val == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(high_order) );

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_shrd(struct regs_decode *decode)
{
	UINT32 low_order, high_order;
	UINT64 val;
	UINT8 n = SREG & 0x1f;

	// result undefined if Ls denotes the same register as Ld or Ldf
	if( SAME_SRC_DST || SAME_SRC_DSTF )
	{
		DEBUG_PRINTF(("Denoted same registers in hyperstone_shrd. PC = %08X\n", PC));
	}
	else
	{
		high_order = DREG;
		low_order  = DREGF;

		val = CONCAT_64(high_order, low_order);

		if( n )
			SET_C((val >> (n - 1)) & 1);
		else
			SET_C(0);

		val >>= n;

		high_order = EXTRACT_64HI(val);
		low_order  = EXTRACT_64LO(val);

		SET_DREG(high_order);
		SET_DREGF(low_order);

		SET_Z( val == 0 ? 1 : 0 );
		SET_N( SIGN_BIT(high_order) );
	}

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_shr(struct regs_decode *decode)
{
	UINT32 ret;
	UINT8 n;

	n = SREG & 0x1f;
	ret = DREG;

	if( n )
		SET_C((ret >> (n - 1)) & 1);
	else
		SET_C(0);

	ret >>= n;

	SET_DREG(ret);
	SET_Z( ret == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(ret) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_sardi(struct regs_decode *decode)
{
	UINT32 low_order, high_order;
	UINT64 val;
	UINT8 sign_bit;

	high_order = DREG;
	low_order  = DREGF;

	val = CONCAT_64(high_order, low_order);

	if( N_VALUE )
		SET_C((val >> (N_VALUE - 1)) & 1);
	else
		SET_C(0);

	sign_bit = val >> 63;
	val >>= N_VALUE;

	if( sign_bit )
	{
		int i;
		for( i = 0; i < N_VALUE; i++ )
		{
			val |= ((UINT64)(0x8000000000000000ULL) >> i);
		}
	}

	high_order = val >> 32;
	low_order  = val & 0xffffffff;

	SET_DREG(high_order);
	SET_DREGF(low_order);

	SET_Z( val == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(high_order) );

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_sard(struct regs_decode *decode)
{
	UINT32 low_order, high_order;
	UINT64 val;
	UINT8 n, sign_bit;

	n = SREG & 0x1f;

	// result undefined if Ls denotes the same register as Ld or Ldf
	if( SAME_SRC_DST || SAME_SRC_DSTF )
	{
		DEBUG_PRINTF(("Denoted same registers in hyperstone_sard. PC = %08X\n", PC));
	}
	else
	{
		high_order = DREG;
		low_order  = DREGF;

		val = CONCAT_64(high_order, low_order);

		if( n )
			SET_C((val >> (n - 1)) & 1);
		else
			SET_C(0);

		sign_bit = val >> 63;

		val >>= n;

		if( sign_bit )
		{
			int i;
			for( i = 0; i < n; i++ )
			{
				val |= ((UINT64)(0x8000000000000000ULL) >> i);
			}
		}

		high_order = val >> 32;
		low_order  = val & 0xffffffff;

		SET_DREG(high_order);
		SET_DREGF(low_order);
		SET_Z( val == 0 ? 1 : 0 );
		SET_N( SIGN_BIT(high_order) );
	}

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_sar(struct regs_decode *decode)
{
	UINT32 ret;
	UINT8 n, sign_bit;

	n = SREG & 0x1f;
	ret = DREG;
	sign_bit = (ret & 0x80000000) >> 31;

	if( n )
		SET_C((ret >> (n - 1)) & 1);
	else
		SET_C(0);

	ret >>= n;

	if( sign_bit )
	{
		int i;
		for( i = 0; i < n; i++ )
		{
			ret |= (0x80000000 >> i);
		}
	}

	SET_DREG(ret);
	SET_Z( ret == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(ret) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_shldi(struct regs_decode *decode)
{
	UINT32 low_order, high_order, tmp;
	UINT64 val, mask;

	high_order = DREG;
	low_order  = DREGF;

	val  = CONCAT_64(high_order, low_order);
	SET_C( (N_VALUE)?(((val<<(N_VALUE-1))&((UINT64)(0x8000000000000000ULL)))?1:0):0);
	mask = ((((UINT64)1) << (32 - N_VALUE)) - 1) ^ 0xffffffff;
	tmp  = high_order << N_VALUE;

	if( ((high_order & mask) && (!(tmp & 0x80000000))) ||
			(((high_order & mask) ^ mask) && (tmp & 0x80000000)) )
		SET_V(1);
	else
		SET_V(0);

	val <<= N_VALUE;

	high_order = EXTRACT_64HI(val);
	low_order  = EXTRACT_64LO(val);

	SET_DREG(high_order);
	SET_DREGF(low_order);

	SET_Z( val == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(high_order) );

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_shld(struct regs_decode *decode)
{
	UINT32 low_order, high_order, tmp, n;
	UINT64 val, mask;

	n = SREG & 0x1f;

	// result undefined if Ls denotes the same register as Ld or Ldf
	if( SAME_SRC_DST || SAME_SRC_DSTF )
	{
		DEBUG_PRINTF(("Denoted same registers in hyperstone_shld. PC = %08X\n", PC));
	}
	else
	{
		high_order = DREG;
		low_order  = DREGF;

		mask = ((((UINT64)1) << (32 - n)) - 1) ^ 0xffffffff;

		val = CONCAT_64(high_order, low_order);
		SET_C( (n)?(((val<<(n-1))&((UINT64)(0x8000000000000000ULL)))?1:0):0);
		tmp = high_order << n;

		if( ((high_order & mask) && (!(tmp & 0x80000000))) ||
				(((high_order & mask) ^ mask) && (tmp & 0x80000000)) )
			SET_V(1);
		else
			SET_V(0);

		val <<= n;

		high_order = EXTRACT_64HI(val);
		low_order  = EXTRACT_64LO(val);

		SET_DREG(high_order);
		SET_DREGF(low_order);

		SET_Z( val == 0 ? 1 : 0 );
		SET_N( SIGN_BIT(high_order) );
	}

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_shl(struct regs_decode *decode)
{
	UINT32 base, ret, n;
	UINT64 mask;

	n    = SREG & 0x1f;
	base = DREG;
	mask = ((((UINT64)1) << (32 - n)) - 1) ^ 0xffffffff;
	SET_C( (n)?(((base<<(n-1))&0x80000000)?1:0):0);
	ret  = base << n;

	if( ((base & mask) && (!(ret & 0x80000000))) ||
			(((base & mask) ^ mask) && (ret & 0x80000000)) )
		SET_V(1);
	else
		SET_V(0);

	SET_DREG(ret);
	SET_Z( ret == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(ret) );

	m_icount -= m_clock_cycles_1;
}

static void reserved(struct regs_decode *decode)
{
	DEBUG_PRINTF(("Executed Reserved opcode. PC = %08X OP = %04X\n", PC, OP));
}

static void hyperstone_testlz(struct regs_decode *decode)
{
	UINT8 zeros = 0;
	UINT32 mask;

	for( mask = 0x80000000; ; mask >>= 1 )
	{
		if( SREG & mask )
			break;
		else
			zeros++;

		if( zeros == 32 )
			break;
	}

	SET_DREG(zeros);

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_rol(struct regs_decode *decode)
{
	UINT32 val, base;
	UINT8 n;
	UINT64 mask;

	n = SREG & 0x1f;

	val = base = DREG;

	mask = ((((UINT64)1) << (32 - n)) - 1) ^ 0xffffffff;

	while( n > 0 )
	{
		val = (val << 1) | ((val & 0x80000000) >> 31);
		n--;
	}

#ifdef MISSIONCRAFT_FLAGS

	if( ((base & mask) && (!(val & 0x80000000))) ||
			(((base & mask) ^ mask) && (val & 0x80000000)) )
		SET_V(1);
	else
		SET_V(0);

#endif

	SET_DREG(val);

	SET_Z( val == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(val) );

	m_icount -= m_clock_cycles_1;
}

//TODO: add trap error
static void hyperstone_ldxx1(struct regs_decode *decode)
{
	UINT32 load;

	if( DST_IS_SR )
	{
		switch( decode->sub_type )
		{
			case 0: // LDBS.A

				load = READ_B(EXTRA_S);
				load |= (load & 0x80) ? 0xffffff00 : 0;
				SET_SREG(load);

				break;

			case 1: // LDBU.A

				load = READ_B(EXTRA_S);
				SET_SREG(load);

				break;

			case 2:

				load = READ_HW(EXTRA_S & ~1);

				if( EXTRA_S & 1 ) // LDHS.A
				{
					load |= (load & 0x8000) ? 0xffff0000 : 0;
				}
				/*
				else          // LDHU.A
				{
				    // nothing more
				}
				*/

				SET_SREG(load);

				break;

			case 3:

				if( (EXTRA_S & 3) == 3 )      // LDD.IOA
				{
					load = IO_READ_W(EXTRA_S & ~3);
					SET_SREG(load);

					load = IO_READ_W((EXTRA_S & ~3) + 4);
					SET_SREGF(load);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else if( (EXTRA_S & 3) == 2 ) // LDW.IOA
				{
					load = IO_READ_W(EXTRA_S & ~3);
					SET_SREG(load);
				}
				else if( (EXTRA_S & 3) == 1 ) // LDD.A
				{
					load = READ_W(EXTRA_S & ~1);
					SET_SREG(load);

					load = READ_W((EXTRA_S & ~1) + 4);
					SET_SREGF(load);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else                      // LDW.A
				{
					load = READ_W(EXTRA_S & ~1);
					SET_SREG(load);
				}

				break;
		}
	}
	else
	{
		switch( decode->sub_type )
		{
			case 0: // LDBS.D

				load = READ_B(DREG + EXTRA_S);
				load |= (load & 0x80) ? 0xffffff00 : 0;
				SET_SREG(load);

				break;

			case 1: // LDBU.D

				load = READ_B(DREG + EXTRA_S);
				SET_SREG(load);

				break;

			case 2:

				load = READ_HW(DREG + (EXTRA_S & ~1));

				if( EXTRA_S & 1 ) // LDHS.D
				{
					load |= (load & 0x8000) ? 0xffff0000 : 0;
				}
				/*
				else          // LDHU.D
				{
				    // nothing more
				}
				*/

				SET_SREG(load);

				break;

			case 3:

				if( (EXTRA_S & 3) == 3 )      // LDD.IOD
				{
					load = IO_READ_W(DREG + (EXTRA_S & ~3));
					SET_SREG(load);

					load = IO_READ_W(DREG + (EXTRA_S & ~3) + 4);
					SET_SREGF(load);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else if( (EXTRA_S & 3) == 2 ) // LDW.IOD
				{
					load = IO_READ_W(DREG + (EXTRA_S & ~3));
					SET_SREG(load);
				}
				else if( (EXTRA_S & 3) == 1 ) // LDD.D
				{
					load = READ_W(DREG + (EXTRA_S & ~1));
					SET_SREG(load);

					load = READ_W(DREG + (EXTRA_S & ~1) + 4);
					SET_SREGF(load);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else                      // LDW.D
				{
					load = READ_W(DREG + (EXTRA_S & ~1));
					SET_SREG(load);
				}

				break;
		}
	}

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_ldxx2(struct regs_decode *decode)
{
	UINT32 load;

	if( DST_IS_PC || DST_IS_SR )
	{
		DEBUG_PRINTF(("Denoted PC or SR in hyperstone_ldxx2. PC = %08X\n", PC));
	}
	else
	{
		switch( decode->sub_type )
		{
			case 0: // LDBS.N

				if(SAME_SRC_DST)
					DEBUG_PRINTF(("LDBS.N denoted same regs @ %08X",PPC));

				load = READ_B(DREG);
				load |= (load & 0x80) ? 0xffffff00 : 0;
				SET_SREG(load);

				if(!SAME_SRC_DST)
					SET_DREG(DREG + EXTRA_S);

				break;

			case 1: // LDBU.N

				if(SAME_SRC_DST)
					DEBUG_PRINTF(("LDBU.N denoted same regs @ %08X",PPC));

				load = READ_B(DREG);
				SET_SREG(load);

				if(!SAME_SRC_DST)
					SET_DREG(DREG + EXTRA_S);

				break;

			case 2:

				load = READ_HW(DREG);

				if( EXTRA_S & 1 ) // LDHS.N
				{
					load |= (load & 0x8000) ? 0xffff0000 : 0;

					if(SAME_SRC_DST)
						DEBUG_PRINTF(("LDHS.N denoted same regs @ %08X",PPC));
				}
				/*
				else          // LDHU.N
				{
				    // nothing more
				}
				*/

				SET_SREG(load);

				if(!SAME_SRC_DST)
					SET_DREG(DREG + (EXTRA_S & ~1));

				break;

			case 3:

				if( (EXTRA_S & 3) == 3 )      // LDW.S
				{
					if(SAME_SRC_DST)
						DEBUG_PRINTF(("LDW.S denoted same regs @ %08X",PPC));

					if(DREG < SP)
						SET_SREG(READ_W(DREG));
					else
						SET_SREG(GET_ABS_L_REG((DREG & 0xfc) >> 2));

					if(!SAME_SRC_DST)
						SET_DREG(DREG + (EXTRA_S & ~3));

					m_icount -= m_clock_cycles_2; // extra cycles
				}
				else if( (EXTRA_S & 3) == 2 ) // Reserved
				{
					DEBUG_PRINTF(("Executed Reserved instruction in hyperstone_ldxx2. PC = %08X\n", PC));
				}
				else if( (EXTRA_S & 3) == 1 ) // LDD.N
				{
					if(SAME_SRC_DST || SAME_SRCF_DST)
						DEBUG_PRINTF(("LDD.N denoted same regs @ %08X",PPC));

					load = READ_W(DREG);
					SET_SREG(load);

					load = READ_W(DREG + 4);
					SET_SREGF(load);

					if(!SAME_SRC_DST && !SAME_SRCF_DST)
						SET_DREG(DREG + (EXTRA_S & ~1));

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else                      // LDW.N
				{
					if(SAME_SRC_DST)
						DEBUG_PRINTF(("LDW.N denoted same regs @ %08X",PPC));

					load = READ_W(DREG);
					SET_SREG(load);

					if(!SAME_SRC_DST)
						SET_DREG(DREG + (EXTRA_S & ~1));
				}

				break;
		}
	}

	m_icount -= m_clock_cycles_1;
}

//TODO: add trap error
static void hyperstone_stxx1(struct regs_decode *decode)
{
	if( SRC_IS_SR )
		SREG = SREGF = 0;

	if( DST_IS_SR )
	{
		switch( decode->sub_type )
		{
			case 0: // STBS.A

				/* TODO: missing trap on range error */
				WRITE_B(EXTRA_S, SREG & 0xff);

				break;

			case 1: // STBU.A

				WRITE_B(EXTRA_S, SREG & 0xff);

				break;

			case 2:

				WRITE_HW(EXTRA_S & ~1, SREG & 0xffff);

				/*
				if( EXTRA_S & 1 ) // STHS.A
				{
				    // TODO: missing trap on range error
				}
				else          // STHU.A
				{
				    // nothing more
				}
				*/

				break;

			case 3:

				if( (EXTRA_S & 3) == 3 )      // STD.IOA
				{
					IO_WRITE_W(EXTRA_S & ~3, SREG);
					IO_WRITE_W((EXTRA_S & ~3) + 4, SREGF);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else if( (EXTRA_S & 3) == 2 ) // STW.IOA
				{
					IO_WRITE_W(EXTRA_S & ~3, SREG);
				}
				else if( (EXTRA_S & 3) == 1 ) // STD.A
				{
					WRITE_W(EXTRA_S & ~1, SREG);
					WRITE_W((EXTRA_S & ~1) + 4, SREGF);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else                      // STW.A
				{
					WRITE_W(EXTRA_S & ~1, SREG);
				}

				break;
		}
	}
	else
	{
		switch( decode->sub_type )
		{
			case 0: // STBS.D

				/* TODO: missing trap on range error */
				WRITE_B(DREG + EXTRA_S, SREG & 0xff);

				break;

			case 1: // STBU.D

				WRITE_B(DREG + EXTRA_S, SREG & 0xff);

				break;

			case 2:

				WRITE_HW(DREG + (EXTRA_S & ~1), SREG & 0xffff);

				/*
				if( EXTRA_S & 1 ) // STHS.D
				{
				    // TODO: missing trap on range error
				}
				else          // STHU.D
				{
				    // nothing more
				}
				*/

				break;

			case 3:

				if( (EXTRA_S & 3) == 3 )      // STD.IOD
				{
					IO_WRITE_W(DREG + (EXTRA_S & ~3), SREG);
					IO_WRITE_W(DREG + (EXTRA_S & ~3) + 4, SREGF);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else if( (EXTRA_S & 3) == 2 ) // STW.IOD
				{
					IO_WRITE_W(DREG + (EXTRA_S & ~3), SREG);
				}
				else if( (EXTRA_S & 3) == 1 ) // STD.D
				{
					WRITE_W(DREG + (EXTRA_S & ~1), SREG);
					WRITE_W(DREG + (EXTRA_S & ~1) + 4, SREGF);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else                      // STW.D
				{
					WRITE_W(DREG + (EXTRA_S & ~1), SREG);
				}

				break;
		}
	}

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_stxx2(struct regs_decode *decode)
{
	if( SRC_IS_SR )
		SREG = SREGF = 0;

	if( DST_IS_PC || DST_IS_SR )
	{
		DEBUG_PRINTF(("Denoted PC or SR in hyperstone_stxx2. PC = %08X\n", PC));
	}
	else
	{
		switch( decode->sub_type )
		{
			case 0: // STBS.N

				/* TODO: missing trap on range error */
				WRITE_B(DREG, SREG & 0xff);
				SET_DREG(DREG + EXTRA_S);

				break;

			case 1: // STBU.N

				WRITE_B(DREG, SREG & 0xff);
				SET_DREG(DREG + EXTRA_S);

				break;

			case 2:

				WRITE_HW(DREG, SREG & 0xffff);
				SET_DREG(DREG + (EXTRA_S & ~1));

				/*
				if( EXTRA_S & 1 ) // STHS.N
				{
				    // TODO: missing trap on range error
				}
				else          // STHU.N
				{
				    // nothing more
				}
				*/

				break;

			case 3:

				if( (EXTRA_S & 3) == 3 )      // STW.S
				{
					if(DREG < SP)
						WRITE_W(DREG, SREG);
					else
					{
						if(((DREG & 0xfc) >> 2) == ((decode->src + GET_FP) % 64) && S_BIT == LOCAL)
							DEBUG_PRINTF(("STW.S denoted the same local register @ %08X\n",PPC));

						SET_ABS_L_REG((DREG & 0xfc) >> 2,SREG);
					}

					SET_DREG(DREG + (EXTRA_S & ~3));

					m_icount -= m_clock_cycles_2; // extra cycles

				}
				else if( (EXTRA_S & 3) == 2 ) // Reserved
				{
					DEBUG_PRINTF(("Executed Reserved instruction in hyperstone_stxx2. PC = %08X\n", PC));
				}
				else if( (EXTRA_S & 3) == 1 ) // STD.N
				{
					WRITE_W(DREG, SREG);
					SET_DREG(DREG + (EXTRA_S & ~1));

					if( SAME_SRCF_DST )
						WRITE_W(DREG + 4, SREGF + (EXTRA_S & ~1));  // because DREG == SREGF and DREG has been incremented
					else
						WRITE_W(DREG + 4, SREGF);

					m_icount -= m_clock_cycles_1; // extra cycle
				}
				else                      // STW.N
				{
					WRITE_W(DREG, SREG);
					SET_DREG(DREG + (EXTRA_S & ~1));
				}

				break;
		}
	}

	m_icount -= m_clock_cycles_1;

	/* Coalesce tight delayed-branch copy/blit loop:
	 *   LDXX2 Ls, Lv, dis; ADDI Lc, -1; DBNE -8; STXX2 Ld, Lv, dis
	 * Triggered right after STXX2 delay slot has jumped PC back to PPC - 8. */
	if (__builtin_expect(PC == PPC - 8u && m_delay.delay_cmd == NO_DELAY && !GET_Z && m_icount >= 8 && !(GET_T && GET_P) && !E132XSInterruptActive(), 0))
	{
		UINT32 tpc = PC;
		UINT16 op0 = READ_OP(tpc);
		if ((op0 >> 8) == 0x97)
		{
			UINT16 op1 = READ_OP(tpc + 4);
			if ((op1 >> 8) == 0x6b && (op1 & 0x0f) == 0x0f && READ_OP(tpc + 6) == 0xe379)
			{
				UINT16 op3 = READ_OP(tpc + 8);
				if ((op3 >> 8) == 0x9f)
				{
					UINT16 dis0 = READ_OP(tpc + 2);
					UINT16 dis1 = READ_OP(tpc + 10);
					UINT32 s_reg = (op0 >> 4) & 0x0f;
					UINT32 v_reg = op0 & 0x0f;
					UINT32 c_reg = (op1 >> 4) & 0x0f;
					UINT32 d_reg = (op3 >> 4) & 0x0f;
					UINT32 sv_reg = op3 & 0x0f;

					if (v_reg == sv_reg && s_reg != d_reg && s_reg != c_reg && s_reg != v_reg && d_reg != c_reg && d_reg != v_reg && c_reg != v_reg)
					{
						UINT32 fp = GET_FP;
						UINT32 s_idx = (s_reg + fp) & 63;
						UINT32 d_idx = (d_reg + fp) & 63;
						UINT32 c_idx = (c_reg + fp) & 63;
						UINT32 v_idx = (v_reg + fp) & 63;
						UINT32 cnt = m_local_regs[c_idx];

						if (dis0 == 0x2002 && dis1 == 0x2002 && cnt > 1)
						{
							/* 16-bit halfword copy/blit: LDHU.N +2; ADDI -1; DBNE -8; STHU.N +2 */
							INT32 iter_cyc = m_clock_cycles_1 * 4;
							INT32 max_it = m_icount / iter_cyc;
							if (timer_time > 0) {
								INT32 t_it = (timer_time - 1) / iter_cyc;
								if (t_it < max_it) max_it = t_it;
							}
							UINT32 n = cnt - 1;
							if ((INT32)n > max_it) n = (UINT32)max_it;
							UINT32 saddr = m_local_regs[s_idx];
							UINT32 daddr = m_local_regs[d_idx];
							if (n > 0 && ((saddr | daddr) & 1u) == 0 && mem[0][saddr >> 12] != NULL)
							{
								UINT32 savail = (0x1000u - (saddr & 0xfffu)) >> 1;
								if (n > savail) n = savail;
								const UINT8 *sp_base = mem[0][saddr >> 12] + (saddr & 0xfffu);

								if (s_e132xs_mvram_ptr && ((daddr & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base))
								{
									UINT32 doff = daddr & s_e132xs_mvram_mask;
									UINT32 davail = ((s_e132xs_mvram_mask + 1u) - doff) >> 1;
									if (n > davail) n = davail;
									if (n > 0)
									{
										const UINT16 *sp = (const UINT16*)sp_base;
										UINT16 *dp = (UINT16*)(s_e132xs_mvram_ptr + doff);
#ifdef LSB_FIRST
										for (UINT32 k = 0; k < n; k++) {
											UINT16 raw = sp[k];
											if (!(raw & 0x8000u)) dp[k] = raw;
										}
#else
										for (UINT32 k = 0; k < n; k++) {
											UINT16 raw = sp[k];
											if (!(raw & 0x0080u)) dp[k] = raw;
										}
#endif
										m_local_regs[v_idx] = (UINT32)e132xs_ld16le((uintptr_t)(sp + n - 1));
										m_local_regs[s_idx] = saddr + (n << 1);
										m_local_regs[d_idx] = daddr + (n << 1);
										m_local_regs[c_idx] = cnt - n;
										m_icount -= (INT32)n * iter_cyc;
									}
								}
								else if (mem[1][daddr >> 12] != NULL)
								{
									UINT32 doff = daddr & 0xfffu;
									UINT32 davail = (0x1000u - doff) >> 1;
									if (n > davail) n = davail;
									if (n > 0)
									{
										UINT8 *dp_base = mem[1][daddr >> 12] + doff;
										memcpy(dp_base, sp_base, (size_t)n << 1);
										m_local_regs[v_idx] = (UINT32)e132xs_ld16le((uintptr_t)(sp_base + ((n - 1) << 1)));
										m_local_regs[s_idx] = saddr + (n << 1);
										m_local_regs[d_idx] = daddr + (n << 1);
										m_local_regs[c_idx] = cnt - n;
										m_icount -= (INT32)n * iter_cyc;
									}
								}
							}
						}
						else if (dis0 == 0x3004 && dis1 == 0x3004 && cnt > 1)
						{
							/* 32-bit word copy/blit: LDW.N +4; ADDI -1; DBNE -8; STW.N +4 */
							INT32 iter_cyc = m_clock_cycles_1 * 4;
							INT32 max_it = m_icount / iter_cyc;
							if (timer_time > 0) {
								INT32 t_it = (timer_time - 1) / iter_cyc;
								if (t_it < max_it) max_it = t_it;
							}
							UINT32 n = cnt - 1;
							if ((INT32)n > max_it) n = (UINT32)max_it;
							UINT32 saddr = m_local_regs[s_idx];
							UINT32 daddr = m_local_regs[d_idx];
							if (n > 0 && ((saddr | daddr) & 3u) == 0 && mem[0][saddr >> 12] != NULL)
							{
								UINT32 savail = (0x1000u - (saddr & 0xfffu)) >> 2;
								if (n > savail) n = savail;
								const UINT8 *sp_base = mem[0][saddr >> 12] + (saddr & 0xfffu);

								if (s_e132xs_mvram_ptr && ((daddr & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base))
								{
									UINT32 doff = daddr & s_e132xs_mvram_mask;
									UINT32 davail = ((s_e132xs_mvram_mask + 1u) - doff) >> 2;
									if (n > davail) n = davail;
									if (n > 0)
									{
										const UINT16 *sp = (const UINT16*)sp_base;
										UINT16 *dp = (UINT16*)(s_e132xs_mvram_ptr + doff);
										UINT32 npix = n << 1;
#ifdef LSB_FIRST
										for (UINT32 k = 0; k < npix; k++) {
											UINT16 raw = sp[k];
											if (!(raw & 0x8000u)) dp[k] = raw;
										}
#else
										for (UINT32 k = 0; k < npix; k++) {
											UINT16 raw = sp[k];
											if (!(raw & 0x0080u)) dp[k] = raw;
										}
#endif
										uintptr_t last_p = (uintptr_t)(sp_base + ((n - 1) << 2));
										m_local_regs[v_idx] = ((UINT32)e132xs_ld16le(last_p) << 16) | (UINT32)e132xs_ld16le(last_p + 2);
										m_local_regs[s_idx] = saddr + (n << 2);
										m_local_regs[d_idx] = daddr + (n << 2);
										m_local_regs[c_idx] = cnt - n;
										m_icount -= (INT32)n * iter_cyc;
									}
								}
								else if (mem[1][daddr >> 12] != NULL)
								{
									UINT32 doff = daddr & 0xfffu;
									UINT32 davail = (0x1000u - doff) >> 2;
									if (n > davail) n = davail;
									if (n > 0)
									{
										UINT8 *dp_base = mem[1][daddr >> 12] + doff;
										memcpy(dp_base, sp_base, (size_t)n << 2);
										uintptr_t last_p = (uintptr_t)(sp_base + ((n - 1) << 2));
										m_local_regs[v_idx] = ((UINT32)e132xs_ld16le(last_p) << 16) | (UINT32)e132xs_ld16le(last_p + 2);
										m_local_regs[s_idx] = saddr + (n << 2);
										m_local_regs[d_idx] = daddr + (n << 2);
										m_local_regs[c_idx] = cnt - n;
										m_icount -= (INT32)n * iter_cyc;
									}
								}
							}
						}
						else if (dis0 == 0x3009 && dis1 == 0x3009 && cnt > 1)
						{
							/* 64-bit doubleword copy/blit: LDD.N +8; ADDI -1; DBNE -8; STD.N +8 */
							UINT32 v1_reg = (v_reg + 1) & 63;
							if (v1_reg != s_reg && v1_reg != d_reg && v1_reg != c_reg)
							{
								INT32 iter_cyc = m_clock_cycles_1 * 6;
								INT32 max_it = m_icount / iter_cyc;
								if (timer_time > 0) {
									INT32 t_it = (timer_time - 1) / iter_cyc;
									if (t_it < max_it) max_it = t_it;
								}
								UINT32 n = cnt - 1;
								if ((INT32)n > max_it) n = (UINT32)max_it;
								UINT32 saddr = m_local_regs[s_idx];
								UINT32 daddr = m_local_regs[d_idx];
								if (n > 0 && ((saddr | daddr) & 3u) == 0 && mem[0][saddr >> 12] != NULL)
								{
									UINT32 savail = (0x1000u - (saddr & 0xfffu)) >> 3;
									if (n > savail) n = savail;
									const UINT8 *sp_base = mem[0][saddr >> 12] + (saddr & 0xfffu);
									UINT32 v1_idx = (v1_reg + fp) & 63;

									if (s_e132xs_mvram_ptr && ((daddr & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base))
									{
										UINT32 doff = daddr & s_e132xs_mvram_mask;
										UINT32 davail = ((s_e132xs_mvram_mask + 1u) - doff) >> 3;
										if (n > davail) n = davail;
										if (n > 0)
										{
											const UINT16 *sp = (const UINT16*)sp_base;
											UINT16 *dp = (UINT16*)(s_e132xs_mvram_ptr + doff);
											UINT32 npix = n << 2;
#ifdef LSB_FIRST
											for (UINT32 k = 0; k < npix; k++) {
												UINT16 raw = sp[k];
												if (!(raw & 0x8000u)) dp[k] = raw;
											}
#else
											for (UINT32 k = 0; k < npix; k++) {
												UINT16 raw = sp[k];
												if (!(raw & 0x0080u)) dp[k] = raw;
											}
#endif
											uintptr_t last_p = (uintptr_t)(sp_base + ((n - 1) << 3));
											m_local_regs[v_idx]  = ((UINT32)e132xs_ld16le(last_p) << 16) | (UINT32)e132xs_ld16le(last_p + 2);
											m_local_regs[v1_idx] = ((UINT32)e132xs_ld16le(last_p + 4) << 16) | (UINT32)e132xs_ld16le(last_p + 6);
											m_local_regs[s_idx] = saddr + (n << 3);
											m_local_regs[d_idx] = daddr + (n << 3);
											m_local_regs[c_idx] = cnt - n;
											m_icount -= (INT32)n * iter_cyc;
										}
									}
									else if (mem[1][daddr >> 12] != NULL)
									{
										UINT32 doff = daddr & 0xfffu;
										UINT32 davail = (0x1000u - doff) >> 3;
										if (n > davail) n = davail;
										if (n > 0)
										{
											UINT8 *dp_base = mem[1][daddr >> 12] + doff;
											memcpy(dp_base, sp_base, (size_t)n << 3);
											uintptr_t last_p = (uintptr_t)(sp_base + ((n - 1) << 3));
											m_local_regs[v_idx]  = ((UINT32)e132xs_ld16le(last_p) << 16) | (UINT32)e132xs_ld16le(last_p + 2);
											m_local_regs[v1_idx] = ((UINT32)e132xs_ld16le(last_p + 4) << 16) | (UINT32)e132xs_ld16le(last_p + 6);
											m_local_regs[s_idx] = saddr + (n << 3);
											m_local_regs[d_idx] = daddr + (n << 3);
											m_local_regs[c_idx] = cnt - n;
											m_icount -= (INT32)n * iter_cyc;
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	else if (__builtin_expect(PC == PPC - 56u && m_delay.delay_cmd == NO_DELAY && !GET_Z && !(GET_T && GET_P) && !E132XSInterruptActive(), 0))
	{
		/* Exact 50/50 RGB555 alpha-blend inner loop (e.g. landbrk scoreboard 0x400233f4..0x4002342f,
		 * 18 instructions = 30 halfwords, 18 * m_clock_cycles_1 cycles per pixel). */
		UINT32 tpc = PC;
		if (READ_OP(tpc) == 0x9728u && READ_OP(tpc + 2u) == 0x2002u && READ_OP(tpc + 54u) == 0xe349u)
		{
			static const UINT16 k_blend50_ops[30] = {
				0x9728, 0x2002, 0x93cd, 0x2000, 0x17ed, 0x8000, 0x7c1f, 0x77d3,
				0xfc1f, 0x1758, 0x8000, 0x7c1f, 0x1708, 0x03e0, 0x2be5, 0x2b0d,
				0xa2e1, 0xa201, 0x7783, 0x7fff, 0x77e3, 0x83e0, 0x7703, 0xfc1f,
				0x3b80, 0x3b8e, 0x6baf, 0xe349, 0x9fc8, 0x2002
			};
			UINT32 match = 1u;
			for (UINT32 i = 2u; i < 30u; i++) {
				if (READ_OP(tpc + (i << 1)) != k_blend50_ops[i]) { match = 0u; break; }
			}
			if (match)
			{
				UINT32 fp = GET_FP;
				UINT32 c_idx = (fp + 10u) & 63u;
				UINT32 cnt = m_local_regs[c_idx];
				INT32 iter_cyc = 18 * (INT32)m_clock_cycles_1;
				if (cnt > 1u && m_icount >= iter_cyc)
				{
					INT32 max_it = m_icount / iter_cyc;
					if (timer_time > 0) {
						INT32 tremain = timer_time - (INT32)m_clock_cycles_1 - 1;
						INT32 t_it = (tremain > 0) ? (tremain / iter_cyc) : 0;
						if (t_it < max_it) max_it = t_it;
					}
					UINT32 n = cnt - 1u;
					if ((INT32)n > max_it) n = (UINT32)max_it;
					if (n > 0u)
					{
						UINT32 s_idx = (fp + 2u) & 63u;
						UINT32 d_idx = (fp + 12u) & 63u;
						UINT32 saddr = m_local_regs[s_idx];
						UINT32 daddr = m_local_regs[d_idx];
						UINT32 last_sv = 0u, last_dv = 0u;
						UINT32 last_l0 = 0u, last_l5 = 0u, last_l8 = 0u, last_l13 = 0u, last_l14 = 0u;
						UINT32 fast_done = 0u;

						if (((saddr | daddr) & 1u) == 0u &&
							s_e132xs_mvram_ptr != NULL &&
							((daddr & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base) &&
							((saddr & ~s_e132xs_mvram_mask) != s_e132xs_mvram_base) &&
							mem[0][saddr >> 12] != NULL)
						{
							UINT32 savail = (0x1000u - (saddr & 0xfffu)) >> 1;
							UINT32 doff = daddr & s_e132xs_mvram_mask;
							UINT32 davail = ((s_e132xs_mvram_mask + 1u) - doff) >> 1;
							if (n <= savail && n <= davail)
							{
								uintptr_t sp = (uintptr_t)(mem[0][saddr >> 12] + (saddr & 0xfffu));
								uintptr_t dp = (uintptr_t)(s_e132xs_mvram_ptr + doff);
								for (UINT32 k = 0u; k < n - 1u; k++) {
									UINT32 sv = (UINT32)e132xs_ld16le(sp + ((uintptr_t)k << 1));
									if (!(sv & 0x8000u)) {
										UINT32 dv = (UINT32)e132xs_ld16le(dp + ((uintptr_t)k << 1));
										UINT32 rb = (((dv & 0x7c1fu) + (sv & 0x7c1fu)) >> 1) & 0x7c1fu;
										UINT32 g  = (((dv & 0x03e0u) + (sv & 0x03e0u)) >> 1) & 0x03e0u;
										e132xs_st16le(dp + ((uintptr_t)k << 1), (UINT16)(rb | g));
									}
								}
								uintptr_t loff = (uintptr_t)(n - 1u) << 1;
								last_sv = (UINT32)e132xs_ld16le(sp + loff);
								last_dv = (UINT32)e132xs_ld16le(dp + loff);
								last_l13 = last_dv & 0x03e0u;
								last_l5  = last_sv & 0x7c1fu;
								last_l14 = (((last_dv & 0x7c1fu) + last_l5) >> 1) & 0x7c1fu;
								last_l0  = ((last_l13 + (last_sv & 0x03e0u)) >> 1) & 0x03e0u;
								last_l8  = (last_sv & 0x8000u) | last_l0 | last_l14;
								if (!(last_l8 & 0x8000u)) {
									e132xs_st16le(dp + loff, (UINT16)last_l8);
								}
								saddr += (n << 1);
								daddr += (n << 1);
								fast_done = 1u;
							}
						}
						if (!fast_done)
						{
							for (UINT32 k = 0u; k < n; k++) {
								last_sv = (UINT32)READ_HW(saddr);
								last_dv = (UINT32)READ_HW(daddr);
								last_l13 = last_dv & 0x03e0u;
								last_l5  = last_sv & 0x7c1fu;
								last_l14 = (((last_dv & 0x7c1fu) + last_l5) >> 1) & 0x7c1fu;
								last_l0  = ((last_l13 + (last_sv & 0x03e0u)) >> 1) & 0x03e0u;
								last_l8  = (last_sv & 0x8000u) | last_l0 | last_l14;
								WRITE_HW(daddr, (UINT16)last_l8);
								saddr += 2u;
								daddr += 2u;
							}
						}

						UINT32 new_cnt = cnt - n;
						UINT32 cnt_prev = new_cnt + 1u;
						m_local_regs[(fp + 0u) & 63u]  = last_l0;
						m_local_regs[s_idx]            = saddr;
						m_local_regs[(fp + 5u) & 63u]  = last_l5;
						m_local_regs[(fp + 8u) & 63u]  = last_l8;
						m_local_regs[c_idx]            = new_cnt;
						m_local_regs[d_idx]            = daddr;
						m_local_regs[(fp + 13u) & 63u] = last_l13;
						m_local_regs[(fp + 14u) & 63u] = last_l14;
						UINT64 ctmp = (UINT64)0xffffffffu + (UINT64)cnt_prev;
						CHECK_C(ctmp);
						CHECK_VADD(0xffffffffu, cnt_prev, ctmp);
						SET_Z(0);
						SET_N(SIGN_BIT(new_cnt));
						m_icount -= (INT32)n * iter_cyc;
					}
				}
			}
		}
	}
}

static void hyperstone_shri(struct regs_decode *decode)
{
	UINT32 val;

	val = DREG;

	if( N_VALUE )
		SET_C((val >> (N_VALUE - 1)) & 1);
	else
		SET_C(0);

	val >>= N_VALUE;

	SET_DREG(val);
	SET_Z( val == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(val) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_sari(struct regs_decode *decode)
{
	UINT32 val;
	UINT8 sign_bit;

	val = DREG;
	sign_bit = (val & 0x80000000) >> 31;

	if( N_VALUE )
		SET_C((val >> (N_VALUE - 1)) & 1);
	else
		SET_C(0);

	val >>= N_VALUE;

	if( sign_bit )
	{
		int i;
		for( i = 0; i < N_VALUE; i++ )
		{
			val |= (0x80000000 >> i);
		}
	}

	SET_DREG(val);
	SET_Z( val == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(val) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_shli(struct regs_decode *decode)
{
	UINT32 val, val2;
	UINT64 mask;

	val  = DREG;
	SET_C( (N_VALUE)?(((val<<(N_VALUE-1))&0x80000000)?1:0):0);
	mask = ((((UINT64)1) << (32 - N_VALUE)) - 1) ^ 0xffffffff;
	val2 = val << N_VALUE;

	if( ((val & mask) && (!(val2 & 0x80000000))) ||
			(((val & mask) ^ mask) && (val2 & 0x80000000)) )
		SET_V(1);
	else
		SET_V(0);

	SET_DREG(val2);
	SET_Z( val2 == 0 ? 1 : 0 );
	SET_N( SIGN_BIT(val2) );

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_mulu(struct regs_decode *decode)
{
	UINT32 low_order, high_order;
	UINT64 double_word;

	// PC or SR aren't denoted, else result is undefined
	if( SRC_IS_PC || SRC_IS_SR || DST_IS_PC || DST_IS_SR  )
	{
		DEBUG_PRINTF(("Denoted PC or SR in hyperstone_mulu instruction. PC = %08X\n", PC));
	}
	else
	{
		double_word = (UINT64)SREG *(UINT64)DREG;

		low_order = double_word & 0xffffffff;
		high_order = double_word >> 32;

		SET_DREG(high_order);
		SET_DREGF(low_order);

		SET_Z( double_word == 0 ? 1 : 0 );
		SET_N( SIGN_BIT(high_order) );
	}

	if(SREG <= 0xffff && DREG <= 0xffff)
		m_icount -= m_clock_cycles_4;
	else
		m_icount -= m_clock_cycles_6;
}

static void hyperstone_muls(struct regs_decode *decode)
{
	UINT32 low_order, high_order;
	INT64 double_word;

	// PC or SR aren't denoted, else result is undefined
	if( SRC_IS_PC || SRC_IS_SR || DST_IS_PC || DST_IS_SR  )
	{
		DEBUG_PRINTF(("Denoted PC or SR in hyperstone_muls instruction. PC = %08X\n", PC));
	}
	else
	{
		double_word = (INT64)(INT32)(SREG) * (INT64)(INT32)(DREG);
		low_order = double_word & 0xffffffff;
		high_order = double_word >> 32;

		SET_DREG(high_order);
		SET_DREGF(low_order);

		SET_Z( double_word == 0 ? 1 : 0 );
		SET_N( SIGN_BIT(high_order) );
	}

	if((SREG >= 0xffff8000 && SREG <= 0x7fff) && (DREG >= 0xffff8000 && DREG <= 0x7fff))
		m_icount -= m_clock_cycles_4;
	else
		m_icount -= m_clock_cycles_6;
}

static void hyperstone_set(struct regs_decode *decode)
{
	int n = N_VALUE;

	if( DST_IS_PC )
	{
		DEBUG_PRINTF(("Denoted PC in hyperstone_set. PC = %08X\n", PC));
	}
	else if( DST_IS_SR )
	{
		//TODO: add fetch opcode when there's the pipeline

		//TODO: no 1!
		m_icount -= m_clock_cycles_1;
	}
	else
	{
		switch( n )
		{
			// SETADR
			case 0:
			{
				UINT32 val;
				val =  (SP & 0xfffffe00) | (GET_FP << 2);

				//plus carry into bit 9
				val += (( (SP & 0x100) && (SIGN_BIT(SR) == 0) ) ? 1 : 0);

				SET_DREG(val);

				break;
			}
			// Reserved
			case 1:
			case 16:
			case 17:
			case 19:
				DEBUG_PRINTF(("Used reserved N value (%d) in hyperstone_set. PC = %08X\n", n, PC));
				break;

			// SETxx
			case 2:
				SET_DREG(1);
				break;

			case 3:
				SET_DREG(0);
				break;

			case 4:
				if( GET_N || GET_Z )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 5:
				if( !GET_N && !GET_Z )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 6:
				if( GET_N )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 7:
				if( !GET_N )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 8:
				if( GET_C || GET_Z )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 9:
				if( !GET_C && !GET_Z )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 10:
				if( GET_C )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 11:
				if( !GET_C )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 12:
				if( GET_Z )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 13:
				if( !GET_Z )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 14:
				if( GET_V )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 15:
				if( !GET_V )
				{
					SET_DREG(1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 18:
				SET_DREG(-1);
				break;

			case 20:
				if( GET_N || GET_Z )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 21:
				if( !GET_N && !GET_Z )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 22:
				if( GET_N )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 23:
				if( !GET_N )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 24:
				if( GET_C || GET_Z )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 25:
				if( !GET_C && !GET_Z )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 26:
				if( GET_C )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 27:
				if( !GET_C )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 28:
				if( GET_Z )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 29:
				if( !GET_Z )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 30:
				if( GET_V )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;

			case 31:
				if( !GET_V )
				{
					SET_DREG(-1);
				}
				else
				{
					SET_DREG(0);
				}

				break;
		}

		m_icount -= m_clock_cycles_1;
	}
}

static void hyperstone_mul(struct regs_decode *decode)
{
	UINT32 single_word;

	// PC or SR aren't denoted, else result is undefined
	if( SRC_IS_PC || SRC_IS_SR || DST_IS_PC || DST_IS_SR  )
	{
		DEBUG_PRINTF(("Denoted PC or SR in hyperstone_mul instruction. PC = %08X\n", PC));
	}
	else
	{
		single_word = (SREG * DREG);// & 0xffffffff; // only the low-order word is taken

		SET_DREG(single_word);

		SET_Z( single_word == 0 ? 1 : 0 );
		SET_N( SIGN_BIT(single_word) );
	}

	if((SREG >= 0xffff8000 && SREG <= 0x7fff) && (DREG >= 0xffff8000 && DREG <= 0x7fff))
		m_icount -= 3 << m_clock_scale;
	else
		m_icount -= 5 << m_clock_scale;
}

static void hyperstone_fadd(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_faddd(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fsub(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fsubd(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fmul(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fmuld(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fdiv(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fdivd(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fcmp(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fcmpd(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fcmpu(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fcmpud(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fcvt(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_fcvtd(struct regs_decode *decode)
{
	execute_software(decode);
	m_icount -= m_clock_cycles_6;
}

static void hyperstone_extend(struct regs_decode *decode)
{
	//TODO: add locks, overflow error and other things
	UINT32 vals, vald;

	vals = SREG;
	vald = DREG;

	switch( EXTRA_U ) // extended opcode
	{
		// signed or unsigned multiplication, single word product
		case EMUL:
		case 0x100: // used in "N" type cpu
		{
			UINT32 result;

			result = vals * vald;
			SET_G_REG(15, result);

			break;
		}
		// unsigned multiplication, double word product
		case EMULU:
		{
			UINT64 result;

			result = (UINT64)vals * (UINT64)vald;
			vals = result >> 32;
			vald = result & 0xffffffff;
			SET_G_REG(14, vals);
			SET_G_REG(15, vald);

			break;
		}
		// signed multiplication, double word product
		case EMULS:
		{
			INT64 result;

			result = (INT64)(INT32)(vals) * (INT64)(INT32)(vald);
			vals = result >> 32;
			vald = result & 0xffffffff;
			SET_G_REG(14, vals);
			SET_G_REG(15, vald);

			break;
		}
		// signed multiply/add, single word product sum
		case EMAC:
		{
			INT32 result;

			result = (INT32)GET_G_REG(15) + ((INT32)(vals) * (INT32)(vald));
			SET_G_REG(15, result);

			break;
		}
		// signed multiply/add, double word product sum
		case EMACD:
		{
			INT64 result;

			result = (INT64)CONCAT_64(GET_G_REG(14), GET_G_REG(15)) + (INT64)((INT64)(INT32)(vals) * (INT64)(INT32)(vald));

			vals = result >> 32;
			vald = result & 0xffffffff;
			SET_G_REG(14, vals);
			SET_G_REG(15, vald);

			break;
		}
		// signed multiply/substract, single word product difference
		case EMSUB:
		{
			INT32 result;

			result = (INT32)GET_G_REG(15) - ((INT32)(vals) * (INT32)(vald));
			SET_G_REG(15, result);

			break;
		}
		// signed multiply/substract, double word product difference
		case EMSUBD:
		{
			INT64 result;

			result = (INT64)CONCAT_64(GET_G_REG(14), GET_G_REG(15)) - (INT64)((INT64)(INT32)(vals) * (INT64)(INT32)(vald));

			vals = result >> 32;
			vald = result & 0xffffffff;
			SET_G_REG(14, vals);
			SET_G_REG(15, vald);

			break;
		}
		// signed half-word multiply/add, single word product sum
		case EHMAC:
		{
			INT32 result;

			result = (INT32)GET_G_REG(15) + ((INT32)((vald & 0xffff0000) >> 16) * (INT32)((vals & 0xffff0000) >> 16)) + ((INT32)(vald & 0xffff) * (INT32)(vals & 0xffff));
			SET_G_REG(15, result);

			break;
		}
		// signed half-word multiply/add, double word product sum
		case EHMACD:
		{
			INT64 result;

			result = (INT64)CONCAT_64(GET_G_REG(14), GET_G_REG(15)) + (INT64)((INT64)(INT32)((vald & 0xffff0000) >> 16) * (INT64)(INT32)((vals & 0xffff0000) >> 16)) + ((INT64)(INT32)(vald & 0xffff) * (INT64)(INT32)(vals & 0xffff));

			vals = result >> 32;
			vald = result & 0xffffffff;
			SET_G_REG(14, vals);
			SET_G_REG(15, vald);

			break;
		}
		// half-word complex multiply
		case EHCMULD:
		{
			UINT32 result;

			result = (((vald & 0xffff0000) >> 16) * ((vals & 0xffff0000) >> 16)) - ((vald & 0xffff) * (vals & 0xffff));
			SET_G_REG(14, result);

			result = (((vald & 0xffff0000) >> 16) * (vals & 0xffff)) + ((vald & 0xffff) * ((vals & 0xffff0000) >> 16));
			SET_G_REG(15, result);

			break;
		}
		// half-word complex multiply/add
		case EHCMACD:
		{
			UINT32 result;

			result = GET_G_REG(14) + (((vald & 0xffff0000) >> 16) * ((vals & 0xffff0000) >> 16)) - ((vald & 0xffff) * (vals & 0xffff));
			SET_G_REG(14, result);

			result = GET_G_REG(15) + (((vald & 0xffff0000) >> 16) * (vals & 0xffff)) + ((vald & 0xffff) * ((vals & 0xffff0000) >> 16));
			SET_G_REG(15, result);

			break;
		}
		// half-word (complex) add/substract
		// Ls is not used and should denote the same register as Ld
		case EHCSUMD:
		{
			UINT32 result;

			result = ((((vals & 0xffff0000) >> 16) + GET_G_REG(14)) << 16) & 0xffff0000;
			result |= ((vals & 0xffff) + GET_G_REG(15)) & 0xffff;
			SET_G_REG(14, result);

			result = ((((vals & 0xffff0000) >> 16) - GET_G_REG(14)) << 16) & 0xffff0000;
			result |= ((vals & 0xffff) - GET_G_REG(15)) & 0xffff;
			SET_G_REG(15, result);

			break;
		}
		// half-word (complex) add/substract with fixed point adjustment
		// Ls is not used and should denote the same register as Ld
		case EHCFFTD:
		{
			UINT32 result;

			result = ((((vals & 0xffff0000) >> 16) + (GET_G_REG(14) >> 15)) << 16) & 0xffff0000;
			result |= ((vals & 0xffff) + (GET_G_REG(15) >> 15)) & 0xffff;
			SET_G_REG(14, result);

			result = ((((vals & 0xffff0000) >> 16) - (GET_G_REG(14) >> 15)) << 16) & 0xffff0000;
			result |= ((vals & 0xffff) - (GET_G_REG(15) >> 15)) & 0xffff;
			SET_G_REG(15, result);

			break;
		}
		// half-word (complex) add/substract with fixed point adjustment and shift
		// Ls is not used and should denote the same register as Ld
		case EHCFFTSD:
		{
			UINT32 result;

			result = (((((vals & 0xffff0000) >> 16) + (GET_G_REG(14) >> 15)) >> 1) << 16) & 0xffff0000;
			result |= ((((vals & 0xffff) + (GET_G_REG(15) >> 15)) >> 1) & 0xffff);
			SET_G_REG(14, result);

			result = (((((vals & 0xffff0000) >> 16) - (GET_G_REG(14) >> 15)) >> 1) << 16) & 0xffff0000;
			result |= ((((vals & 0xffff) - (GET_G_REG(15) >> 15)) >> 1) & 0xffff);
			SET_G_REG(15, result);

			break;
		}
		default:
			DEBUG_PRINTF(("Executed Illegal extended opcode (%X). PC = %08X\n", EXTRA_U, PC));
			break;
	}

	m_icount -= m_clock_cycles_1; //TODO: with the latency it can change
}

static void hyperstone_do(struct regs_decode *)
{
//	fatalerror("Executed hyperstone_do instruction. PC = %08X\n", PPC);
}

static void hyperstone_ldwr(struct regs_decode *decode)
{
	SET_SREG(READ_W(DREG));

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_lddr(struct regs_decode *decode)
{
	SET_SREG(READ_W(DREG));
	SET_SREGF(READ_W(DREG + 4));

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_ldwp(struct regs_decode *decode)
{
	SET_SREG(READ_W(DREG));

	// post increment the destination register if it's different from the source one
	// (needed by Hidden Catch)
	if(!(decode->src == decode->dst && S_BIT == LOCAL))
		SET_DREG(DREG + 4);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_lddp(struct regs_decode *decode)
{
	SET_SREG(READ_W(DREG));
	SET_SREGF(READ_W(DREG + 4));

	// post increment the destination register if it's different from the source one
	// and from the "next source" one
	if(!(decode->src == decode->dst && S_BIT == LOCAL) &&   !SAME_SRCF_DST )
	{
		SET_DREG(DREG + 8);
	}
	else
	{
		DEBUG_PRINTF(("LDD.P denoted same regs @ %08X",PPC));
	}

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_stwr(struct regs_decode *decode)
{
	if( SRC_IS_SR )
		SREG = 0;

	WRITE_W(DREG, SREG);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_stdr(struct regs_decode *decode)
{
	if( SRC_IS_SR )
		SREG = SREGF = 0;

	WRITE_W(DREG, SREG);
	WRITE_W(DREG + 4, SREGF);

	m_icount -= m_clock_cycles_2;
}

static void hyperstone_stwp(struct regs_decode *decode)
{
	if( SRC_IS_SR )
		SREG = 0;

	WRITE_W(DREG, SREG);
	SET_DREG(DREG + 4);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_stdp(struct regs_decode *decode)
{
	if( SRC_IS_SR )
		SREG = SREGF = 0;

	WRITE_W(DREG, SREG);
	SET_DREG(DREG + 8);

	if( SAME_SRCF_DST )
		WRITE_W(DREG + 4, SREGF + 8); // because DREG == SREGF and DREG has been incremented
	else
		WRITE_W(DREG + 4, SREGF);

	m_icount -= m_clock_cycles_2;

	/* Coalesce 64-bit memcpy loop:
	 *   CMPI Lc, 8; BN +8; LDDP Ls, Lv; ADDI Lc, -8; DBR -10; STDP Ld, Lv
	 * Triggered right after STDP delay slot jumped PC back to PPC - 10. */
	if (__builtin_expect(PC == PPC - 10u && m_delay.delay_cmd == NO_DELAY && m_icount >= 14 && !(GET_T && GET_P) && !E132XSInterruptActive(), 0))
	{
		UINT32 tpc = PC;
		UINT16 op0 = READ_OP(tpc);
		if ((op0 >> 8) == 0x62 && (op0 & 0x0f) == 0x08 && READ_OP(tpc + 2) == 0xf808)
		{
			UINT16 op2 = READ_OP(tpc + 4);
			UINT16 op3 = READ_OP(tpc + 6);
			if ((op2 >> 8) == 0xd7 && (op3 >> 8) == 0x6b && (op3 & 0x0f) == 0x08 && READ_OP(tpc + 8) == 0xec77)
			{
				UINT16 op5 = READ_OP(tpc + 10);
				if ((op5 >> 8) == 0xdf)
				{
					UINT32 c_reg  = (op0 >> 4) & 0x0f;
					UINT32 c3_reg = (op3 >> 4) & 0x0f;
					UINT32 s_reg  = (op2 >> 4) & 0x0f;
					UINT32 v_reg  = op2 & 0x0f;
					UINT32 d_reg  = (op5 >> 4) & 0x0f;
					UINT32 sv_reg = op5 & 0x0f;
					UINT32 v1_reg = (v_reg + 1) & 63;

					if (c_reg == c3_reg && v_reg == sv_reg &&
						s_reg != d_reg && s_reg != c_reg && s_reg != v_reg && s_reg != v1_reg &&
						d_reg != c_reg && d_reg != v_reg && d_reg != v1_reg &&
						c_reg != v_reg && c_reg != v1_reg)
					{
						UINT32 fp = GET_FP;
						UINT32 s_idx  = (s_reg + fp) & 63;
						UINT32 d_idx  = (d_reg + fp) & 63;
						UINT32 c_idx  = (c_reg + fp) & 63;
						UINT32 v_idx  = (v_reg + fp) & 63;
						UINT32 v1_idx = (v1_reg + fp) & 63;
						INT32 cnt = (INT32)m_local_regs[c_idx];
						INT32 iter_cyc = m_clock_cycles_1 * 3 + m_clock_cycles_2 * 2;

						if (cnt >= 16 && m_icount >= iter_cyc)
						{
							INT32 max_it = m_icount / iter_cyc;
							if (timer_time > 0) {
								INT32 t_it = (timer_time - 1) / iter_cyc;
								if (t_it < max_it) max_it = t_it;
							}
							UINT32 n = (UINT32)((cnt - 8) >> 3);
							if ((INT32)n > max_it) n = (UINT32)max_it;
							UINT32 saddr = m_local_regs[s_idx];
							UINT32 daddr = m_local_regs[d_idx];

							if (n > 0 && ((saddr | daddr) & 3u) == 0 && mem[0][saddr >> 12] != NULL)
							{
								UINT32 savail = (0x1000u - (saddr & 0xfffu)) >> 3;
								if (n > savail) n = savail;
								const UINT8 *sp_base = mem[0][saddr >> 12] + (saddr & 0xfffu);

								if (s_e132xs_mvram_ptr && ((daddr & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base))
								{
									UINT32 doff = daddr & s_e132xs_mvram_mask;
									UINT32 davail = ((s_e132xs_mvram_mask + 1u) - doff) >> 3;
									if (n > davail) n = davail;
									if (n > 0)
									{
										const UINT16 *sp = (const UINT16*)sp_base;
										UINT16 *dp = (UINT16*)(s_e132xs_mvram_ptr + doff);
										UINT32 npix = n << 2;
#ifdef LSB_FIRST
										for (UINT32 k = 0; k < npix; k++) {
											UINT16 raw = sp[k];
											if (!(raw & 0x8000u)) dp[k] = raw;
										}
#else
										for (UINT32 k = 0; k < npix; k++) {
											UINT16 raw = sp[k];
											if (!(raw & 0x0080u)) dp[k] = raw;
										}
#endif
										uintptr_t last_p = (uintptr_t)(sp_base + ((n - 1) << 3));
										m_local_regs[v_idx]  = ((UINT32)e132xs_ld16le(last_p) << 16) | (UINT32)e132xs_ld16le(last_p + 2);
										m_local_regs[v1_idx] = ((UINT32)e132xs_ld16le(last_p + 4) << 16) | (UINT32)e132xs_ld16le(last_p + 6);
										m_local_regs[s_idx] = saddr + (n << 3);
										m_local_regs[d_idx] = daddr + (n << 3);
										m_local_regs[c_idx] = (UINT32)(cnt - (INT32)(n << 3));
										m_icount -= (INT32)n * iter_cyc;
									}
								}
								else if (mem[1][daddr >> 12] != NULL)
								{
									UINT32 doff = daddr & 0xfffu;
									UINT32 davail = (0x1000u - doff) >> 3;
									if (n > davail) n = davail;
									if (n > 0)
									{
										UINT8 *dp_base = mem[1][daddr >> 12] + doff;
										memcpy(dp_base, sp_base, (size_t)n << 3);
										uintptr_t last_p = (uintptr_t)(sp_base + ((n - 1) << 3));
										m_local_regs[v_idx]  = ((UINT32)e132xs_ld16le(last_p) << 16) | (UINT32)e132xs_ld16le(last_p + 2);
										m_local_regs[v1_idx] = ((UINT32)e132xs_ld16le(last_p + 4) << 16) | (UINT32)e132xs_ld16le(last_p + 6);
										m_local_regs[s_idx] = saddr + (n << 3);
										m_local_regs[d_idx] = daddr + (n << 3);
										m_local_regs[c_idx] = (UINT32)(cnt - (INT32)(n << 3));
										m_icount -= (INT32)n * iter_cyc;
									}
								}
							}
						}
					}
				}
			}
		}
	}
}

static void hyperstone_dbv(struct regs_decode *decode)
{
	if( GET_V )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbnv(struct regs_decode *decode)
{
	if( !GET_V )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbe(struct regs_decode *decode) //or DBZ
{
	if( GET_Z )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbne(struct regs_decode *decode) //or DBNZ
{
	if( !GET_Z )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbc(struct regs_decode *decode) //or DBST
{
	if( GET_C )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbnc(struct regs_decode *decode) //or DBHE
{
	if( !GET_C )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbse(struct regs_decode *decode)
{
	if( GET_C || GET_Z )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbht(struct regs_decode *decode)
{
	if( !GET_C && !GET_Z )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbn(struct regs_decode *decode) //or DBLT
{
	if( GET_N )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbnn(struct regs_decode *decode) //or DBGE
{
	if( !GET_N )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dble(struct regs_decode *decode)
{
	if( GET_N || GET_Z )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbgt(struct regs_decode *decode)
{
	if( !GET_N && !GET_Z )
		execute_dbr(decode);

	m_icount -= m_clock_cycles_1;
}

static void hyperstone_dbr(struct regs_decode *decode)
{
	execute_dbr(decode);
}

static void hyperstone_frame(struct regs_decode *)
{
	INT8 difference; // really it's 7 bits
	UINT8 realfp = GET_FP - SRC_CODE;

	SET_FP(realfp);
	SET_FL(DST_CODE);
	SET_M(0);

	difference = ((SP & 0x1fc) >> 2) + (64 - 10) - (realfp + GET_FL);

	/* convert to 8 bits */
	if(difference > 63)
		difference = (INT8)(difference|0x80);
	else if( difference < -64 )
		difference = difference & 0x7f;

	if( difference < 0 ) // else it's finished
	{
		UINT8 tmp_flag;

		tmp_flag = ( SP >= UB ? 1 : 0 );

		do
		{
			WRITE_W(SP, GET_ABS_L_REG((SP & 0xfc) >> 2));
			SP += 4;
			difference++;

		} while(difference != 0);

		if( tmp_flag )
		{
			UINT32 addr = get_trap_addr(TRAPNO_FRAME_ERROR);
			execute_exception(addr);
		}
	}

	//TODO: no 1!
	m_icount -= m_clock_cycles_1;
}

static void hyperstone_call(struct regs_decode *decode)
{
	if( SRC_IS_SR )
		SREG = 0;

	if( !DST_CODE )
		decode->dst = 16;

	EXTRA_S = (EXTRA_S & ~1) + SREG;

	SET_ILC(m_instruction_length & 3);

	SET_DREG((PC & 0xfffffffe) | GET_S);
	SET_DREGF(SR);

	SET_FP(GET_FP + decode->dst);

	SET_FL(6); //default value for call
	SET_M(0);

	PPC = PC;
	PC = EXTRA_S; // const value

	m_intblock = 2;

	//TODO: add interrupt locks, errors, ....

	//TODO: no 1!
	m_icount -= m_clock_cycles_1;
}

static void hyperstone_bv(struct regs_decode *decode)
{
	if( GET_V )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bnv(struct regs_decode *decode)
{
	if( !GET_V )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_be(struct regs_decode *decode) //or BZ
{
	if( GET_Z )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bne(struct regs_decode *decode) //or BNZ
{
	if( !GET_Z )
	{
		execute_br(decode);
		/* Coalesce exact tight 64-bit fill loop: STDP Ld, Ls; ADDI Lc, -1; BNE -6 */
		if (__builtin_expect(EXTRA_S == -6 && m_icount >= 10 && m_delay.delay_cmd == NO_DELAY && m_intblock == 0 && !(GET_T && GET_P), 0))
		{
			UINT32 tpc = PC;
			UINT16 op0 = READ_OP(tpc);
			if ((op0 >> 8) == 0xdf)
			{
				UINT16 op1 = READ_OP(tpc + 2);
				if ((op1 >> 8) == 0x6b && (op1 & 0x0f) == 0x0f && READ_OP(tpc + 4) == 0xf37b)
				{
					UINT32 d = (op0 >> 4) & 0x0f;
					UINT32 s = op0 & 0x0f;
					UINT32 c = (op1 >> 4) & 0x0f;
					UINT32 s1 = (s + 1) & 63;
					if (s != d && s1 != d && c != d && c != s && c != s1)
					{
						UINT32 fp = GET_FP;
						UINT32 d_idx = (d + fp) & 63;
						UINT32 c_idx = (c + fp) & 63;
						UINT32 cnt = m_local_regs[c_idx];
						INT32 iter_cyc = m_clock_cycles_2 + m_clock_cycles_1 + m_clock_cycles_2;
						if (cnt > 1 && m_icount >= iter_cyc)
						{
							INT32 max_it = m_icount / iter_cyc;
							if (timer_time > 0) {
								INT32 t_it = (timer_time - 1) / iter_cyc;
								if (t_it < max_it) max_it = t_it;
							}
							UINT32 n = cnt - 1;
							if ((INT32)n > max_it) n = (UINT32)max_it;
							if (n > 0)
							{
								UINT32 addr = m_local_regs[d_idx];
								UINT32 val0 = m_local_regs[(s + fp) & 63];
								UINT32 val1 = m_local_regs[(s1 + fp) & 63];
								if (s_e132xs_mvram_ptr && ((addr & ~s_e132xs_mvram_mask) == s_e132xs_mvram_base) && ((addr & 3u) == 0))
								{
									UINT32 off = addr & s_e132xs_mvram_mask;
									UINT32 avail = ((s_e132xs_mvram_mask + 1u) - off) >> 3;
									if (n > avail) n = avail;
									if (n > 0)
									{
										UINT32 m0 = val0 & 0x80008000u;
										UINT32 m1 = val1 & 0x80008000u;
										if (m0 == 0x80008000u && m1 == 0x80008000u)
										{
											/* all 4 pixels transparent: pure advance */
										}
										else if (m0 == 0 && m1 == 0)
										{
											uintptr_t p = (uintptr_t)s_e132xs_mvram_ptr + off;
											UINT16 h0 = (UINT16)(val0 >> 16), h1 = (UINT16)val0;
											UINT16 h2 = (UINT16)(val1 >> 16), h3 = (UINT16)val1;
											for (UINT32 k = 0; k < n; k++, p += 8) {
												e132xs_st16le(p + 0, h0);
												e132xs_st16le(p + 2, h1);
												e132xs_st16le(p + 4, h2);
												e132xs_st16le(p + 6, h3);
											}
										}
										else
										{
											uintptr_t p = (uintptr_t)s_e132xs_mvram_ptr + off;
											UINT16 h0 = (UINT16)(val0 >> 16), h1 = (UINT16)val0;
											UINT16 h2 = (UINT16)(val1 >> 16), h3 = (UINT16)val1;
											for (UINT32 k = 0; k < n; k++, p += 8) {
												if (!(val0 & 0x80000000u)) e132xs_st16le(p + 0, h0);
												if (!(val0 & 0x00008000u)) e132xs_st16le(p + 2, h1);
												if (!(val1 & 0x80000000u)) e132xs_st16le(p + 4, h2);
												if (!(val1 & 0x00008000u)) e132xs_st16le(p + 6, h3);
											}
										}
										m_local_regs[d_idx] = addr + (n << 3);
										m_local_regs[c_idx] = cnt - n;
										INT32 spent = (INT32)n * iter_cyc;
										m_icount -= spent;
									}
								}
								else if ((addr & 1u) == 0 && mem[1][addr >> 12] != NULL)
								{
									UINT32 off = addr & 0xfffu;
									UINT32 avail = (0x1000u - off) >> 3;
									if (n > avail) n = avail;
									if (n > 0)
									{
										uintptr_t p = (uintptr_t)mem[1][addr >> 12] + off;
										UINT16 h0 = (UINT16)(val0 >> 16), h1 = (UINT16)val0;
										UINT16 h2 = (UINT16)(val1 >> 16), h3 = (UINT16)val1;
										for (UINT32 k = 0; k < n; k++, p += 8) {
											e132xs_st16le(p + 0, h0);
											e132xs_st16le(p + 2, h1);
											e132xs_st16le(p + 4, h2);
											e132xs_st16le(p + 6, h3);
										}
										m_local_regs[d_idx] = addr + (n << 3);
										m_local_regs[c_idx] = cnt - n;
										INT32 spent = (INT32)n * iter_cyc;
										m_icount -= spent;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bc(struct regs_decode *decode) //or BST
{
	if( GET_C )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bnc(struct regs_decode *decode) //or BHE
{
	if( !GET_C )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bse(struct regs_decode *decode)
{
	if( GET_C || GET_Z )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bht(struct regs_decode *decode)
{
	if( !GET_C && !GET_Z )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bn(struct regs_decode *decode) //or BLT
{
	if( GET_N )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bnn(struct regs_decode *decode) //or BGE
{
	if( !GET_N )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_ble(struct regs_decode *decode)
{
	if( GET_N || GET_Z )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_bgt(struct regs_decode *decode)
{
	if( !GET_N && !GET_Z )
		execute_br(decode);
	else
		m_icount -= m_clock_cycles_1;
}

static void hyperstone_br(struct regs_decode *decode)
{
	execute_br(decode);
}

static void hyperstone_trap(struct regs_decode *)
{
	UINT8 code, trapno;
	UINT32 addr;

	trapno = (OP & 0xfc) >> 2;

	addr = get_trap_addr(trapno);
	code = ((OP & 0x300) >> 6) | (OP & 0x03);

	switch( code )
	{
		case TRAPLE:
			if( GET_N || GET_Z )
				execute_trap(addr);

			break;

		case TRAPGT:
			if( !GET_N && !GET_Z )
				execute_trap(addr);

			break;

		case TRAPLT:
			if( GET_N )
				execute_trap(addr);

			break;

		case TRAPGE:
			if( !GET_N )
				execute_trap(addr);

			break;

		case TRAPSE:
			if( GET_C || GET_Z )
				execute_trap(addr);

			break;

		case TRAPHT:
			if( !GET_C && !GET_Z )
				execute_trap(addr);

			break;

		case TRAPST:
			if( GET_C )
				execute_trap(addr);

			break;

		case TRAPHE:
			if( !GET_C )
				execute_trap(addr);

			break;

		case TRAPE:
			if( GET_Z )
				execute_trap(addr);

			break;

		case TRAPNE:
			if( !GET_Z )
				execute_trap(addr);

			break;

		case TRAPV:
			if( GET_V )
				execute_trap(addr);

			break;

		case TRAP:
			execute_trap(addr);

			break;
	}

	m_icount -= m_clock_cycles_1;
}


#include "e132xsop.inc"

static void core_set_irq_line(INT32, INT32 line, INT32 state)
{
	E132XSSetIRQLine(line, state);
}

cpu_core_config E132XSConfig =
{
	"e132xs",
	E132XSOpen,
	E132XSClose,
	program_read_byte_16be,
	program_write_byte_16be,
	E132XSGetActive,
	E132XSTotalCycles32,
	E132XSNewFrame,
	E132XSIdle,
	core_set_irq_line,
	E132XSRun,
	E132XSRunEnd,
	E132XSReset,
	E132XSScan,
	E132XSExit,
	0xffffffff,
	1
};

static void map_internal_ram(UINT32 size)
{
	for (INT32 i = 0; i < 0x20000000; i += size)
	{
		E132XSMapMemory(internal_ram,	0xc0000000 + i, 0xc0000000 + i + (size - 1), MAP_RAM);
	}
}

static void core_init(int scale_mask)
{
	memset(m_global_regs, 0, sizeof(UINT32) * 32);
	memset(m_local_regs, 0, sizeof(UINT32) * 64);
	m_ppc = 0;
	m_op = 0;
	m_trap_entry = 0;
	m_clock_scale_mask = 0;
	m_clock_scale = 0;
	m_clock_cycles_1 = 0;
	m_clock_cycles_2 = 0;
	m_clock_cycles_4 = 0;
	m_clock_cycles_6 = 0;

	m_tr_base_cycles = 0;
	m_tr_base_value = 0;
	m_tr_clocks_per_tick = 0;
	m_timer_int_pending = 0;

	m_instruction_length = 0;
	m_intblock = 0;

	m_icount = 0;

	timer_time = -1;
	timer_param = 0;
	m_clock_scale_mask = scale_mask;
}

void E132XSInit(INT32 , INT32 type, INT32 )
{
	s_e132xs_mvram_ptr = NULL;
	s_e132xs_mvram_base = 0;
	s_e132xs_mvram_mask = 0;
#ifdef __PS3__
	if (!mem[0]) {
		mem[0] = (UINT8**)BurnMalloc(0x100000 * sizeof(UINT8*));
		mem[1] = (UINT8**)BurnMalloc(0x100000 * sizeof(UINT8*));
	}
	if (mem[0]) memset(mem[0], 0, 0x100000 * sizeof(UINT8*));
	if (mem[1]) memset(mem[1], 0, 0x100000 * sizeof(UINT8*));
#else
	memset (mem, 0, sizeof(mem));
#endif

	write_byte_handler = NULL;
	write_word_handler = NULL;
	write_dword_handler = NULL;
	read_byte_handler = NULL;
	read_word_handler = NULL;
	read_dword_handler = NULL;
	io_write_dword_handler = NULL;
	io_read_dword_handler = NULL;

	CpuCheatRegister(0, &E132XSConfig);

	switch (type)
	{
		case TYPE_E116T:
			core_init(0);
			map_internal_ram(0x1000);
		break;

		case TYPE_E116XT:
			core_init(3);
			map_internal_ram(0x2000);
		break;

		case TYPE_E116XS:
			core_init(7);
			map_internal_ram(0x4000);
		break;

		case TYPE_E116XSR:
			core_init(7);
			map_internal_ram(0x4000);
		break;

		case TYPE_E132N:
			core_init(0);
			map_internal_ram(0x1000);
		break;

		case TYPE_E132T:
			core_init(0);
			map_internal_ram(0x1000);
		break;

		case TYPE_E132XN:
			core_init(3);
			map_internal_ram(0x2000);
		break;

		case TYPE_E132XT:
			core_init(3);
			map_internal_ram(0x2000);
		break;

		case TYPE_E132XS:
			core_init(7);
			map_internal_ram(0x4000);
		break;

		case TYPE_E132XSR:
			core_init(7);
			map_internal_ram(0x4000);
		break;

		case TYPE_GMS30C2116:
			core_init(0);
			map_internal_ram(0x1000);
		break;

		case TYPE_GMS30C2132:
			core_init(0);
			map_internal_ram(0x1000);
		break;

		case TYPE_GMS30C2216:
			core_init(0);
			map_internal_ram(0x2000);
		break;

		case TYPE_GMS30C2232:
			core_init(0);
			map_internal_ram(0x2000);
		break;
	}
}

void E132XSReset()
{
	//TODO: Add different reset initializations for BCR, MCR, FCR, TPR

	m_tr_clocks_per_tick = 2;

	hyperstone_set_trap_entry(E132XS_ENTRY_MEM3); /* default entry point @ MEM3 */

	set_global_register(BCR_REGISTER, ~0);
	set_global_register(MCR_REGISTER, ~0);
	set_global_register(FCR_REGISTER, ~0);
	set_global_register(TPR_REGISTER, 0xc000000);

	PC = get_trap_addr(TRAPNO_RESET);

	SET_FP(0);
	SET_FL(2);

	SET_M(0);
	SET_T(0);
	SET_L(1);
	SET_S(1);

	SET_L_REG(0, (PC & 0xfffffffe) | GET_S);
	SET_L_REG(1, SR);

	m_icount = 0;
	m_icount -= m_clock_cycles_2;
	itotal_cycles = 0;
	utotal_cycles = 0;
	n_cycles = 0;

	m_hold_irq = 0;
	sleep_until_int = 0;
}

INT32 E132XSGetActive()
{
	return 0;
}

void E132XSOpen(INT32 nCpu)
{
	if (nCpu){}
}

void E132XSClose()
{
}

void E132XSExit()
{
	s_e132xs_mvram_ptr = NULL;
	s_e132xs_mvram_base = 0;
	s_e132xs_mvram_mask = 0;
#ifdef __PS3__
	if (mem[0]) {
		BurnFree(mem[0]);
		mem[0] = NULL;
	}
	if (mem[1]) {
		BurnFree(mem[1]);
		mem[1] = NULL;
	}
#endif
}

INT64 E132XSTotalCycles()
{
	return utotal_cycles + (n_cycles - m_icount);
}

INT32 E132XSTotalCycles32()
{
	return E132XSTotalCycles();
}

void E132XSNewFrame()
{
	utotal_cycles = 0;
}

INT32 E132XSScan(INT32 nAction)
{
	SCAN_VAR(m_global_regs);
	SCAN_VAR(m_local_regs);

	SCAN_VAR(internal_ram);

	SCAN_VAR(m_ppc);          // previous pc
	SCAN_VAR(m_op);           // opcode
	SCAN_VAR(m_trap_entry);   // entry point to get trap address

	SCAN_VAR(m_clock_scale_mask);
	SCAN_VAR(m_clock_scale);
	SCAN_VAR(m_clock_cycles_1);
	SCAN_VAR(m_clock_cycles_2);
	SCAN_VAR(m_clock_cycles_4);
	SCAN_VAR(m_clock_cycles_6);

	SCAN_VAR(m_tr_base_cycles);
	SCAN_VAR(m_tr_base_value);
	SCAN_VAR(m_tr_clocks_per_tick);
	SCAN_VAR(m_timer_int_pending);

	SCAN_VAR(timer_time);
	SCAN_VAR(timer_param);
	SCAN_VAR(m_hold_irq);

	SCAN_VAR(m_delay);

	SCAN_VAR(m_instruction_length);
	SCAN_VAR(m_intblock);

	SCAN_VAR(m_icount);
	SCAN_VAR(itotal_cycles); // internal total cycles (timers etc)
	SCAN_VAR(utotal_cycles); // user-total cycles (E132XSTotalCycles() / E132XSNewFrame() etc..)
	SCAN_VAR(n_cycles);

	return 0;
}

void E132XSSetIRQLine(INT32 line, INT32 state)
{
	if (state) sleep_until_int = 0;

	switch (state) {
		case CPU_IRQSTATUS_HOLD:
			execute_set_input(line, 2);
			break;
		case CPU_IRQSTATUS_AUTO:
			execute_set_input(line, 1);
			E132XSRun(10);
			execute_set_input(line, 0);
			break;
		default:
			execute_set_input(line, state ? 1 : 0);
			E132XSRun(10);
			break;
	}
}

void E132XSBurnUntilInt()
{
	sleep_until_int = 1;
}

INT32 E132XSIdle(INT32 cycles)
{
	utotal_cycles += cycles;

	return cycles;
}

static INT32 end_run = 0;

static void e132xs_try_coalesce_rom_checksum(UINT32 tpc, INT32 timer_rem)
{
	/* Exact signature of the 16-bit stride-4 byte-pair ROM checksum loop
	 * (e.g. landbrk 0x4002315c..0x40023187, 22 halfwords = 0x2c bytes). */
	if (READ_OP(tpc) != 0x2758u || READ_OP(tpc + 2u) != 0x6a84u)
		return;

	static const UINT16 k_ck_ops[22] = {
		0x2758, 0x6a84, 0x9754, 0x1001, 0x1739, 0x8000, 0xffff, 0x1744,
		0x8000, 0xffff, 0x2b34, 0x9354, 0x1000, 0x1744, 0x8000, 0xffff,
		0x2b34, 0x1793, 0x8000, 0xffff, 0x2380, 0xf855
	};
	for (UINT32 i = 2; i < 22u; i++) {
		if (READ_OP(tpc + (i << 1)) != k_ck_ops[i])
			return;
	}

	UINT32 fp = GET_FP;
	INT32 lim = (INT32)m_local_regs[fp & 63u];
	INT32 cur = (INT32)m_local_regs[(fp + 8u) & 63u];
	INT64 diff = (INT64)lim - (INT64)cur;
	if (diff <= 4)
		return;
	INT64 rem_iters = ((diff + 3) >> 2) - 1;
	if (rem_iters <= 0)
		return;

	INT32 iter_cyc = 13 * (INT32)m_clock_cycles_1;
	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc) avail_cyc = timer_rem;
	INT32 max_it = avail_cyc / iter_cyc;
	if (max_it <= 0)
		return;
	INT32 n = (rem_iters > (INT64)max_it) ? max_it : (INT32)rem_iters;

	UINT32 addr = (UINT32)cur;
	UINT32 sum = m_local_regs[(fp + 9u) & 63u] & 0xffffu;
	UINT32 last_b = 0;
	for (INT32 k = 0; k < n; k++) {
		UINT32 b0 = (UINT32)READ_B(addr);
		UINT32 b1 = (UINT32)READ_B(addr + 1u);
		sum = (sum + b0 + b1) & 0xffffu;
		last_b = b1;
		addr += 4u;
	}

	m_local_regs[(fp + 3u) & 63u] = sum;
	m_local_regs[(fp + 4u) & 63u] = last_b;
	m_local_regs[(fp + 5u) & 63u] = addr - 3u;
	m_local_regs[(fp + 8u) & 63u] = addr;
	m_local_regs[(fp + 9u) & 63u] = sum;
	UINT64 cmp_tmp = (UINT64)addr - (UINT64)(UINT32)lim;
	CHECK_VSUB((UINT32)lim, addr, cmp_tmp);
	SET_Z(0);
	SET_N(1);
	SET_C(addr < (UINT32)lim ? 1 : 0);
	SET_M(0);
	m_icount -= n * iter_cyc;
}

static void e132xs_try_coalesce_rgb555_fade(UINT32 tpc, INT32 timer_rem)
{
	/* Exact signature of the 2-pixel RGB555 saturating-subtract fade inner loop
	 * (e.g. landbrk 0x4002319c..0x40023223, 68 halfwords = 0x88 bytes). */
	if (READ_OP(tpc) != 0x9718u || READ_OP(tpc + 2u) != 0x3004u)
		return;

	static const UINT16 k_fade_ops[68] = {
		0x9718, 0x3004,
		0x2748, 0x2758, 0x2768, 0xa34a, 0xaa56, 0xa35b, 0xaa6b, 0xa36b,
		0x4b40, 0x4b50, 0x4b60, 0x6240, 0xf816, 0xab4a, 0x2b74, 0x6250,
		0xf812, 0xab55, 0x2b75, 0x6260, 0xf80e, 0xab60, 0x2b76, 0xfc0a,
		0x3f44, 0xfc6b, 0x3f55, 0xfc6f, 0x3f66, 0x2748, 0x2758, 0x2768,
		0xab41, 0xa34b, 0xab56, 0xa35b, 0xab6b, 0xa36b, 0x4b40, 0x4b50,
		0x4b60, 0x6240, 0xf814, 0xaa4a, 0x2b74, 0x6250, 0xf810, 0xaa55,
		0x2b75, 0x6260, 0xf80c, 0x2b76, 0xfc0a, 0x3f44, 0xfc6d, 0x3f55,
		0xfc71, 0x3f66, 0x6b1c, 0x9f17, 0x3004, 0x3f77, 0x6b9f, 0xf204,
		0xfcff, 0xff79
	};
	for (UINT32 i = 2; i < 68; i++) {
		if (READ_OP(tpc + (i << 1)) != k_fade_ops[i])
			return;
	}

	UINT32 fp = GET_FP;
	UINT32 l0_idx = fp & 63u;
	UINT32 l1_idx = (fp + 1u) & 63u;
	UINT32 l4_idx = (fp + 4u) & 63u;
	UINT32 l5_idx = (fp + 5u) & 63u;
	UINT32 l6_idx = (fp + 6u) & 63u;
	UINT32 l7_idx = (fp + 7u) & 63u;
	UINT32 l8_idx = (fp + 8u) & 63u;
	UINT32 l9_idx = (fp + 9u) & 63u;

	UINT32 cnt = m_local_regs[l9_idx];
	if (cnt <= 1u || m_local_regs[l7_idx] != 0u)
		return;

	INT32 c1 = (INT32)m_clock_cycles_1;
	INT32 max_iter_cyc = 66 * c1;
	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc)
		avail_cyc = timer_rem;
	if (avail_cyc < max_iter_cyc)
		return;

	UINT32 addr = m_local_regs[l1_idx];
	UINT32 fade = m_local_regs[l0_idx];
	UINT32 done = 0;
	UINT32 last_raw = 0, last_l4 = 0, last_l5 = 0, last_l6 = 0;
	INT32 spent = 0;

	while (cnt > 1u && (avail_cyc - spent) >= max_iter_cyc)
	{
		UINT32 raw = READ_W(addr);
		UINT32 out = 0;
		INT32 cyc = 31;
		UINT32 d;

		d = (raw >> 26) - fade;
		if ((INT32)d >= 0) { out += (d << 26); cyc += 4; } else { cyc += 6; }
		d = ((raw << 6) >> 27) - fade;
		if ((INT32)d >= 0) { out += (d << 21); cyc += 4; } else { cyc += 6; }
		d = ((raw << 11) >> 27) - fade;
		if ((INT32)d >= 0) { out += (d << 16); cyc += 6; } else { cyc += 4; }

		d = ((raw << 17) >> 27) - fade;
		if ((INT32)d >= 0) { out += (d << 10); last_l4 = (d << 10); cyc += 4; } else { last_l4 = 0; cyc += 6; }
		d = ((raw << 22) >> 27) - fade;
		if ((INT32)d >= 0) { out += (d << 5);  last_l5 = (d << 5);  cyc += 4; } else { last_l5 = 0; cyc += 6; }
		d = ((raw << 27) >> 27) - fade;
		if ((INT32)d >= 0) { out += d;         last_l6 = d;         cyc += 5; } else { last_l6 = 0; cyc += 4; }

		WRITE_W(addr, out);
		addr += 4u;
		cnt--;
		done++;
		last_raw = raw;
		spent += cyc * c1;
	}

	if (done > 0u)
	{
		UINT32 cnt_prev = cnt + 1u;
		m_local_regs[l1_idx] = addr;
		m_local_regs[l4_idx] = last_l4;
		m_local_regs[l5_idx] = last_l5;
		m_local_regs[l6_idx] = last_l6;
		m_local_regs[l7_idx] = 0u;
		m_local_regs[l8_idx] = last_raw;
		m_local_regs[l9_idx] = cnt;
		SET_Z(0);
		SET_N(SIGN_BIT(cnt));
		SET_C(1);
		SET_V(cnt_prev == 0x80000000u ? 1 : 0);
		SET_M(0);
		m_icount -= spent;
	}
}

static void e132xs_try_coalesce_affine_hw_copy(UINT32 tpc, UINT32 ldhu_pc, INT32 timer_rem)
{
	/* Self-proving coalescer for straight-line affine 16-bit pixel copy loops:
	 *   [tpc .. ldhu_pc): pure MOV/ADD/ADDI/SHLI/MUL/LD(G4) computing L11(src), L12(dst), L13++, L6=L13
	 *   ldhu_pc+0: 93 bb 20 00  LDHU.D L11, L11, 0
	 *   ldhu_pc+4: 9b cb 20 00  STHU.D L12, L11, 0
	 *   ldhu_pc+8: 23 6e        CMP    L6, L14
	 *   ldhu_pc+10: f8 xx       BN     tpc */
	if (READ_OP(ldhu_pc) != 0x93bbu || READ_OP(ldhu_pc + 2u) != 0x2000u || READ_OP(ldhu_pc + 6u) != 0x2000u)
		return;

	UINT32 fp = GET_FP;
	INT32 cur = (INT32)m_local_regs[(fp + 13u) & 63u];
	INT32 lim = (INT32)m_local_regs[(fp + 14u) & 63u];
	if (cur >= lim - 1)
		return;
	INT32 rem_iters = lim - cur - 1;

	UINT32 val[16], der[16];
	for (UINT32 k = 0; k < 16u; k++) {
		val[k] = m_local_regs[(fp + k) & 63u];
		der[k] = 0u;
	}
	der[13] = 1u;

	UINT32 wr = 0u, rbw = 0u;
	UINT32 g4 = m_global_regs[4];
	UINT32 stk_min = 0xffffffffu, stk_max = 0u;
	INT32 cyc = 5; /* LDHU(1) + STHU(1) + CMP(1) + BN(2) */
	UINT32 p = tpc;

	while (p < ldhu_pc)
	{
		UINT16 w = READ_OP(p);
		UINT32 hi = (UINT32)(w >> 8);
		UINT32 d = (UINT32)((w >> 4) & 15u);
		UINT32 s = (UINT32)(w & 15u);

		if (hi == 0x27u) { /* MOV Ld, Ls */
			if (!(wr & (1u << s))) rbw |= (1u << s);
			val[d] = val[s];
			der[d] = der[s];
			wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0x2bu) { /* ADD Ld, Ls */
			if (!(wr & (1u << d))) rbw |= (1u << d);
			if (!(wr & (1u << s))) rbw |= (1u << s);
			val[d] += val[s];
			der[d] += der[s];
			wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0x6au && s != 0u) { /* ADDI Ld, imm4 */
			if (!(wr & (1u << d))) rbw |= (1u << d);
			val[d] += s;
			wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0xaau) { /* SHLI Ld, n */
			if (!(wr & (1u << d))) rbw |= (1u << d);
			val[d] <<= s;
			der[d] <<= s;
			wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0xbfu) { /* MUL Ld, Ls */
			if (!(wr & (1u << d))) rbw |= (1u << d);
			if (!(wr & (1u << s))) rbw |= (1u << s);
			if (der[d] != 0u && der[s] != 0u) return; /* non-linear */
			der[d] = der[d] * val[s] + val[d] * der[s];
			val[d] = val[d] * val[s];
			wr |= (1u << d);
			cyc += 5;
			p += 2u;
		} else if (hi == 0x91u) { /* LDXX1.D G4, Ls, dis */
			if (d != 4u || p + 4u > ldhu_pc) return;
			UINT16 dis = READ_OP(p + 2u);
			if (E_BIT(dis)) return;
			UINT32 dd = DD(dis);
			INT32 off = (INT32)(dis & 0x0fffu);
			if (S_BIT_CONST(dis)) off |= (INT32)0xfffff000u;
			UINT32 a = g4 + (UINT32)(off & ~1);
			UINT32 loaded;
			if (dd == 2u) {
				loaded = READ_HW(a);
				if (off & 1) loaded |= (loaded & 0x8000u) ? 0xffff0000u : 0u;
				if (a < stk_min) stk_min = a;
				if (a + 2u > stk_max) stk_max = a + 2u;
			} else if (dd == 3u && (off & 3) == 0) {
				loaded = READ_W(a);
				if (a < stk_min) stk_min = a;
				if (a + 4u > stk_max) stk_max = a + 4u;
			} else {
				return;
			}
			val[s] = loaded;
			der[s] = 0u;
			wr |= (1u << s);
			cyc += 1;
			p += 4u;
		} else {
			return;
		}
	}

	if (p != ldhu_pc) return;
	if ((wr & rbw) != (1u << 13)) return;
	if (val[13] != (UINT32)(cur + 1) || der[13] != 1u) return;
	if (val[6] != (UINT32)(cur + 1) || der[6] != 1u) return;
	if (der[11] != 2u || der[12] != 2u) return;

	INT32 iter_cyc = cyc * (INT32)m_clock_cycles_1;
	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc) avail_cyc = timer_rem;
	INT32 max_it = avail_cyc / iter_cyc;
	if (max_it <= 0) return;
	if (rem_iters > max_it) rem_iters = max_it;

	UINT32 src = val[11];
	UINT32 dst = val[12];
	UINT32 nbytes = (UINT32)rem_iters << 1;
	UINT32 src_end = src + nbytes;
	UINT32 dst_end = dst + nbytes;
	if (src_end <= src || dst_end <= dst) return;
	if (stk_min < stk_max && dst < stk_max && dst_end > stk_min) return;
	if (dst < src_end && dst_end > src) return;

	for (INT32 k = 0; k < rem_iters; k++) {
		UINT16 px = (UINT16)READ_HW(src);
		WRITE_HW(dst, px);
		src += 2u;
		dst += 2u;
	}

	UINT32 new_cur = (UINT32)(cur + rem_iters);
	m_local_regs[(fp + 13u) & 63u] = new_cur;
	m_local_regs[(fp + 6u) & 63u] = new_cur;
	UINT64 cmp_tmp = (UINT64)new_cur - (UINT64)(UINT32)lim;
	CHECK_VSUB((UINT32)lim, new_cur, cmp_tmp);
	SET_Z(0);
	SET_N(1);
	SET_C(new_cur < (UINT32)lim ? 1 : 0);
	SET_M(0);
	m_icount -= rem_iters * iter_cyc;
}

struct e132xs_read_set {
	UINT32 lo[24];
	UINT32 hi[24];
	INT32 n;
};

static inline INT32 e132xs_read_set_add(struct e132xs_read_set *rs, UINT32 a, UINT32 sz)
{
	if (rs->n >= 24) return 0;
	rs->lo[rs->n] = a;
	rs->hi[rs->n] = a + sz;
	rs->n++;
	return 1;
}

static inline INT32 e132xs_read_set_overlaps(const struct e132xs_read_set *rs, INT64 dmin, INT64 dmax)
{
	for (INT32 i = 0; i < rs->n; i++) {
		if (dmin < (INT64)rs->hi[i] && dmax > (INT64)rs->lo[i])
			return 1;
	}
	return 0;
}

static INT32 e132xs_eval_affine3_range(
	UINT32 p_start, UINT32 p_end,
	UINT32 val[16], UINT32 d_o[16], UINT32 d_y[16], UINT32 d_x[16],
	UINT32 *wr, UINT32 *rbw, UINT32 *sub_wr, UINT32 *sub_rbw,
	UINT32 g4, UINT32 g6, struct e132xs_read_set *rset,
	INT32 allow_dbnn, UINT32 invariant_mask, INT32 *out_cyc)
{
	UINT32 p = p_start;
	INT32 cyc = 0;
	INT32 last_cmp_n = -1;

	while (p < p_end)
	{
		UINT16 w = READ_OP(p);
		UINT32 hi = (UINT32)(w >> 8);
		UINT32 d = (UINT32)((w >> 4) & 15u);
		UINT32 s = (UINT32)(w & 15u);

		if (hi == 0x27u) { /* MOV Ld, Ls */
			if (!(*wr & (1u << s))) *rbw |= (1u << s);
			if (sub_rbw && !(*sub_wr & (1u << s))) *sub_rbw |= (1u << s);
			val[d] = val[s]; d_o[d] = d_o[s]; d_y[d] = d_y[s]; d_x[d] = d_x[s];
			*wr |= (1u << d);
			if (sub_wr) *sub_wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0x2bu) { /* ADD Ld, Ls */
			if (!(*wr & (1u << d))) *rbw |= (1u << d);
			if (!(*wr & (1u << s))) *rbw |= (1u << s);
			if (sub_rbw && !(*sub_wr & (1u << d))) *sub_rbw |= (1u << d);
			if (sub_rbw && !(*sub_wr & (1u << s))) *sub_rbw |= (1u << s);
			val[d] += val[s]; d_o[d] += d_o[s]; d_y[d] += d_y[s]; d_x[d] += d_x[s];
			*wr |= (1u << d);
			if (sub_wr) *sub_wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0x4bu) { /* SUB Ld, Ls */
			if (!(*wr & (1u << d))) *rbw |= (1u << d);
			if (!(*wr & (1u << s))) *rbw |= (1u << s);
			if (sub_rbw && !(*sub_wr & (1u << d))) *sub_rbw |= (1u << d);
			if (sub_rbw && !(*sub_wr & (1u << s))) *sub_rbw |= (1u << s);
			val[d] -= val[s]; d_o[d] -= d_o[s]; d_y[d] -= d_y[s]; d_x[d] -= d_x[s];
			*wr |= (1u << d);
			if (sub_wr) *sub_wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0x66u) { /* MOVI Ld, imm4 */
			val[d] = s; d_o[d] = 0u; d_y[d] = 0u; d_x[d] = 0u;
			*wr |= (1u << d);
			if (sub_wr) *sub_wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0x6au && s != 0u) { /* ADDI Ld, imm4 */
			if (!(*wr & (1u << d))) *rbw |= (1u << d);
			if (sub_rbw && !(*sub_wr & (1u << d))) *sub_rbw |= (1u << d);
			val[d] += s;
			*wr |= (1u << d);
			if (sub_wr) *sub_wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0xaau) { /* SHLI Ld, n */
			if (!(*wr & (1u << d))) *rbw |= (1u << d);
			if (sub_rbw && !(*sub_wr & (1u << d))) *sub_rbw |= (1u << d);
			val[d] <<= s; d_o[d] <<= s; d_y[d] <<= s; d_x[d] <<= s;
			*wr |= (1u << d);
			if (sub_wr) *sub_wr |= (1u << d);
			cyc += 1;
			p += 2u;
		} else if (hi == 0xbfu) { /* MUL Ld, Ls */
			if (!(*wr & (1u << d))) *rbw |= (1u << d);
			if (!(*wr & (1u << s))) *rbw |= (1u << s);
			if (sub_rbw && !(*sub_wr & (1u << d))) *sub_rbw |= (1u << d);
			if (sub_rbw && !(*sub_wr & (1u << s))) *sub_rbw |= (1u << s);
			UINT32 nd = d_o[d] | d_y[d] | d_x[d];
			UINT32 ns = d_o[s] | d_y[s] | d_x[s];
			if (nd != 0u && ns != 0u) return 0;
			d_o[d] = d_o[d] * val[s] + val[d] * d_o[s];
			d_y[d] = d_y[d] * val[s] + val[d] * d_y[s];
			d_x[d] = d_x[d] * val[s] + val[d] * d_x[s];
			val[d] = val[d] * val[s];
			*wr |= (1u << d);
			if (sub_wr) *sub_wr |= (1u << d);
			cyc += 5;
			p += 2u;
		} else if (hi == 0x91u && (d == 4u || d == 6u)) { /* LDXX1.D G4/G6, Ls, dis */
			if (p + 4u > p_end) return 0;
			UINT16 dis = READ_OP(p + 2u);
			UINT32 dd = DD(dis);
			INT32 off;
			UINT32 isz = 4u;
			if (E_BIT(dis)) {
				if (p + 6u > p_end) return 0;
				UINT16 dis2 = READ_OP(p + 4u);
				off = (INT32)(((UINT32)(dis & 0x0fffu) << 16) | (UINT32)dis2);
				if (S_BIT_CONST(dis)) off |= (INT32)0xf0000000u;
				isz = 6u;
			} else {
				off = (INT32)(dis & 0x0fffu);
				if (S_BIT_CONST(dis)) off |= (INT32)0xfffff000u;
			}
			UINT32 base_reg = (d == 4u) ? g4 : g6;
			UINT32 a = base_reg + (UINT32)(off & ~1);
			UINT32 loaded;
			if (dd == 2u) {
				loaded = READ_HW(a);
				if (off & 1) loaded |= (loaded & 0x8000u) ? 0xffff0000u : 0u;
				if (!e132xs_read_set_add(rset, a, 2u)) return 0;
			} else if (dd == 3u && (off & 3) == 0) {
				loaded = READ_W(a);
				if (!e132xs_read_set_add(rset, a, 4u)) return 0;
			} else {
				return 0;
			}
			val[s] = loaded; d_o[s] = 0u; d_y[s] = 0u; d_x[s] = 0u;
			*wr |= (1u << s);
			if (sub_wr) *sub_wr |= (1u << s);
			cyc += 1;
			p += isz;
		} else if (allow_dbnn && hi == 0x23u) { /* CMP Ld, Ls before DBNN */
			if (!(*wr & (1u << d))) *rbw |= (1u << d);
			if (!(*wr & (1u << s))) *rbw |= (1u << s);
			if (sub_rbw && !(*sub_wr & (1u << d))) *sub_rbw |= (1u << d);
			if (sub_rbw && !(*sub_wr & (1u << s))) *sub_rbw |= (1u << s);
			UINT32 inv_d = ((invariant_mask & 1u) ? d_o[d] : 0u) | ((invariant_mask & 2u) ? d_y[d] : 0u) | d_x[d];
			UINT32 inv_s = ((invariant_mask & 1u) ? d_o[s] : 0u) | ((invariant_mask & 2u) ? d_y[s] : 0u) | d_x[s];
			if (inv_d != 0u || inv_s != 0u) return 0;
			last_cmp_n = ((INT32)val[d] < (INT32)val[s]) ? 1 : 0;
			cyc += 1;
			p += 2u;
		} else if (allow_dbnn && hi == 0xe9u && !(w & 0x80u)) { /* DBNN not-taken check */
			if (last_cmp_n != 1) return 0;
			last_cmp_n = -1;
			cyc += 1;
			p += 2u;
		} else {
			return 0;
		}
	}
	if (p != p_end) return 0;
	*out_cyc = cyc;
	return 1;
}

static void e132xs_try_coalesce_affine_tile_row(UINT32 out_start, UINT32 bn_out_pc, INT32 timer_rem)
{
	/* Self-proving coalescer for 3-level nested mosaic/tile copy loops:
	 *   optional DIVS modulo guard at out_start: if ((outer_reg % *(G4+d_off)) != 0) goto out_ftr
	 *   out_start .. mid_start: tile-Y init (L15=0, tile_h in L7)
	 *   mid_start .. in_start:  tile-X init (L13=0, tile_w in L14)
	 *   in_start  .. ldhu_pc:   pure affine pixel address calculation for L11(src), L12(dst)
	 *   ldhu_pc   .. ldhu_pc+12: LDHU.D L11,L11,0; STHU.D L12,L11,0; CMP L6,L14; BN in_start
	 *   ldhu_pc+12.. bn_mid_pc+2: L15++; CMP L15, tile_h; BN mid_start
	 *   bn_mid_pc+2..bn_out_pc+4: outer_reg += step(1|2); CMP outer_reg, lim; BN(32) out_start */
	UINT32 ldhu_pc = 0u;
	for (UINT32 scan = bn_out_pc - 20u; scan >= bn_out_pc - 48u && scan > out_start; scan -= 2u) {
		if (READ_OP(scan) == 0x93bbu && READ_OP(scan + 2u) == 0x2000u &&
			READ_OP(scan + 4u) == 0x9bcbu && READ_OP(scan + 6u) == 0x2000u &&
			READ_OP(scan + 8u) == 0x236eu) {
			UINT16 bn_in = READ_OP(scan + 10u);
			if ((bn_in & 0xff81u) == 0xf801u) {
				ldhu_pc = scan;
				break;
			}
		}
	}
	if (!ldhu_pc) return;

	UINT16 bn_in = READ_OP(ldhu_pc + 10u);
	INT32 rel_in = (INT32)((bn_in & 0x7eu) | 0xffffff80u);
	UINT32 in_start = (ldhu_pc + 12u) + (UINT32)rel_in;
	if (in_start <= out_start || in_start >= ldhu_pc) return;

	/* Parse mid_ftr starting at ldhu_pc + 12 */
	UINT32 mf = ldhu_pc + 12u;
	if (READ_OP(mf) != 0x6af1u || READ_OP(mf + 2u) != 0x276fu) return;
	UINT32 mf_reload_is_mem = 0u;
	UINT32 mf_reload_reg = 0u;
	UINT16 mf_reload_dis = 0u;
	UINT32 bn_mid_pc = 0u;
	UINT16 w_mf2 = READ_OP(mf + 4u);
	if ((w_mf2 & 0xfff0u) == 0x2770u) {
		/* MOV L7, Lr; CMP L6, L7; BN mid_start */
		mf_reload_reg = w_mf2 & 15u;
		if (READ_OP(mf + 6u) != 0x2367u) return;
		bn_mid_pc = mf + 8u;
	} else if (w_mf2 == 0x9147u) {
		/* LDXX1.D G4, L7, dis; CMP L6, L7; BN mid_start */
		mf_reload_is_mem = 1u;
		mf_reload_dis = READ_OP(mf + 6u);
		if (E_BIT(mf_reload_dis) || READ_OP(mf + 8u) != 0x2367u) return;
		bn_mid_pc = mf + 10u;
	} else {
		return;
	}
	UINT16 bn_mid = READ_OP(bn_mid_pc);
	if ((bn_mid & 0xff81u) != 0xf801u) return;
	INT32 rel_mid = (INT32)((bn_mid & 0x7eu) | 0xffffff80u);
	UINT32 mid_start = (bn_mid_pc + 2u) + (UINT32)rel_mid;
	if (mid_start <= out_start || mid_start >= in_start) return;

	UINT32 fp = GET_FP;
	UINT32 g4 = m_global_regs[4];
	UINT32 g6 = m_global_regs[6];
	struct e132xs_read_set rset;
	rset.n = 0;

	/* Parse out_ftr from bn_mid_pc + 2 to bn_out_pc */
	UINT32 of = bn_mid_pc + 2u;
	UINT32 of_len = bn_out_pc - of;
	UINT32 outer_reg = 0u, lim_reg = 0u;
	INT32 outer_step = 0, cyc_out_ftr = 0;
	INT32 ftr_mode = 0; /* 1: L6 vs lim_reg (LDW G4); 3: L7 vs L6 (computed expr) */
	INT32 outer_lim = 0;
	if (of_len == 10u) {
		/* Pattern 1: ADDI Lo, 1; MOV L6, Lo; LDW.D G4, Ll, dis; CMP L6, Ll; BN(32) */
		UINT16 w0 = READ_OP(of);
		UINT16 w1 = READ_OP(of + 2u);
		UINT16 w2 = READ_OP(of + 4u);
		UINT16 w3 = READ_OP(of + 6u);
		UINT16 w4 = READ_OP(of + 8u);
		if ((w0 & 0xff0fu) != 0x6a01u) return;
		outer_reg = (w0 >> 4) & 15u;
		if (w1 != (UINT16)(0x2760u | outer_reg)) return;
		if ((w2 & 0xfff0u) != 0x9140u || E_BIT(w3) || DD(w3) != 3u) return;
		lim_reg = w2 & 15u;
		if (w4 != (UINT16)(0x2360u | lim_reg)) return;
		INT32 lim_off = (INT32)(w3 & 0x0fffu);
		if (S_BIT_CONST(w3)) lim_off |= (INT32)0xfffff000u;
		if ((lim_off & 3) != 0) return;
		UINT32 lim_addr = g4 + (UINT32)lim_off;
		if (!e132xs_read_set_add(&rset, lim_addr, 4u)) return;
		outer_lim = (INT32)READ_W(lim_addr);
		if (outer_lim != (INT32)m_local_regs[(fp + lim_reg) & 63u]) return;
		outer_step = 1;
		cyc_out_ftr = 6;
		ftr_mode = 1;
	} else if (of_len == 14u && (READ_OP(of) & 0xfff0u) == 0x2760u) {
		/* Pattern 2: MOV L6, Lo; ADDI L6, 2; MOV Lo, L6; MOV L6, Lo; LDW.D G4, Ll, dis; CMP L6, Ll; BN(32) */
		UINT16 w0 = READ_OP(of);
		UINT16 w1 = READ_OP(of + 2u);
		UINT16 w2 = READ_OP(of + 4u);
		UINT16 w3 = READ_OP(of + 6u);
		UINT16 w4 = READ_OP(of + 8u);
		UINT16 w5 = READ_OP(of + 10u);
		UINT16 w6 = READ_OP(of + 12u);
		outer_reg = w0 & 15u;
		if (w1 != 0x6a62u || w2 != (UINT16)(0x2706u | (outer_reg << 4)) || w3 != w0) return;
		if ((w4 & 0xfff0u) != 0x9140u || E_BIT(w5) || DD(w5) != 3u) return;
		lim_reg = w4 & 15u;
		if (w6 != (UINT16)(0x2360u | lim_reg)) return;
		INT32 lim_off = (INT32)(w5 & 0x0fffu);
		if (S_BIT_CONST(w5)) lim_off |= (INT32)0xfffff000u;
		if ((lim_off & 3) != 0) return;
		UINT32 lim_addr = g4 + (UINT32)lim_off;
		if (!e132xs_read_set_add(&rset, lim_addr, 4u)) return;
		outer_lim = (INT32)READ_W(lim_addr);
		if (outer_lim != (INT32)m_local_regs[(fp + lim_reg) & 63u]) return;
		outer_step = 2;
		cyc_out_ftr = 8;
		ftr_mode = 1;
	} else if (of_len >= 12u && of_len <= 24u && (READ_OP(of) & 0xff0fu) == 0x6a01u &&
			   READ_OP(bn_out_pc - 2u) == 0x2376u) {
		/* Pattern 3: ADDI Lo, 1; MOV L7, Lo; <expr into L6>; CMP L7, L6; BN(32) */
		outer_reg = (READ_OP(of) >> 4) & 15u;
		if (READ_OP(of + 2u) != (UINT16)(0x2770u | outer_reg)) return;
		outer_step = 1;
		outer_lim = (INT32)m_local_regs[(fp + 6u) & 63u];
		ftr_mode = 3;
	} else {
		return;
	}

	if (outer_reg == 6u || outer_reg == 7u || outer_reg == 13u || outer_reg == 14u || outer_reg == 15u) return;

	INT32 outer_cur = (INT32)m_local_regs[(fp + outer_reg) & 63u];
	INT64 diff = (INT64)outer_lim - (INT64)outer_cur;
	if (diff <= (INT64)outer_step) return;
	INT64 rem_outer = ((diff + (INT64)outer_step - 1) / (INT64)outer_step) - 1;
	if (rem_outer <= 0) return;

	/* Optional DIVS modulo guard at out_start:
	 *   MOV L6, Lo; LDW.D G4, L4, div_dis; MOV L8, L6; DBNN +4; SUB L7,L7; NEG L8,L8;
	 *   DIVS L7,L4; DBNC +4; MOV L6,L7; NEG L6,L6; CMPI L6,0; BNE(16|32) of */
	INT32 has_mod_guard = 0;
	INT32 div_val = 0;
	UINT32 eval_out_start = out_start;
	if (outer_step == 1 && outer_cur >= 0 && out_start + 0x1cu <= mid_start &&
		READ_OP(out_start + 0x00u) == (UINT16)(0x2760u | outer_reg) &&
		READ_OP(out_start + 0x02u) == 0x9144u &&
		READ_OP(out_start + 0x06u) == 0x2786u &&
		READ_OP(out_start + 0x08u) == 0xe904u &&
		READ_OP(out_start + 0x0au) == 0x4b77u &&
		READ_OP(out_start + 0x0cu) == 0x5b88u &&
		READ_OP(out_start + 0x0eu) == 0x0f74u &&
		READ_OP(out_start + 0x10u) == 0xe504u &&
		READ_OP(out_start + 0x12u) == 0x2767u &&
		READ_OP(out_start + 0x14u) == 0x5b66u &&
		READ_OP(out_start + 0x16u) == 0x6260u) {
		UINT16 div_dis = READ_OP(out_start + 0x04u);
		if (E_BIT(div_dis) || DD(div_dis) != 3u) return;
		INT32 div_off = (INT32)(div_dis & 0x0fffu);
		if (S_BIT_CONST(div_dis)) div_off |= (INT32)0xfffff000u;
		if ((div_off & 3) != 0) return;
		UINT16 w_bne = READ_OP(out_start + 0x18u);
		if ((w_bne >> 8) != 0xf3u) return;
		UINT32 bne_end;
		INT32 rel_bne;
		if (w_bne & 0x80u) {
			UINT16 nxt = READ_OP(out_start + 0x1au);
			rel_bne = (INT32)(((UINT32)(w_bne & 0x7fu) << 16) | (UINT32)(nxt & 0xfffeu) | ((nxt & 1u) ? 0xff800000u : 0u));
			bne_end = out_start + 0x1cu;
		} else {
			rel_bne = (INT32)((w_bne & 0x7eu) | ((w_bne & 1u) ? 0xffffff80u : 0u));
			bne_end = out_start + 0x1au;
		}
		if (bne_end + (UINT32)rel_bne != of || bne_end > mid_start) return;
		UINT32 div_addr = g4 + (UINT32)div_off;
		if (!e132xs_read_set_add(&rset, div_addr, 4u)) return;
		div_val = (INT32)READ_W(div_addr);
		if (div_val <= 0) return;
		has_mod_guard = 1;
		eval_out_start = bne_end;
	}

	UINT32 val[16], d_o[16], d_y[16], d_x[16];
	for (UINT32 k = 0u; k < 16u; k++) {
		val[k] = m_local_regs[(fp + k) & 63u];
		d_o[k] = 0u; d_y[k] = 0u; d_x[k] = 0u;
	}
	d_o[outer_reg] = (UINT32)outer_step;

	UINT32 wr = 0u, rbw = 0u;
	if (has_mod_guard) {
		/* On any drawn iteration (L0 % div_val == 0), guard leaves L4=div_val, L6=0, L7=0.
		 * Leave L8 unwritten in wr so reading L8 before overwriting fails rbw check. */
		val[4] = (UINT32)div_val;
		val[6] = 0u;
		val[7] = 0u;
		wr = (1u << 4) | (1u << 6) | (1u << 7);
		rbw = (1u << outer_reg);
	}
	INT32 cyc_out_hdr = 0, cyc_mid_hdr = 0, cyc_in_body = 0;

	if (!e132xs_eval_affine3_range(eval_out_start, mid_start, val, d_o, d_y, d_x,
			&wr, &rbw, NULL, NULL, g4, g6, &rset, 1, 1u, &cyc_out_hdr))
		return;
	if (val[15] != 0u || d_o[15] != 0u || d_o[7] != 0u) return;
	INT32 tile_h = (INT32)val[7];
	if (tile_h < 1 || tile_h > 240) return;
	d_y[15] = 1u;

	UINT32 mid_wr = 0u, mid_rbw = 0u;
	if (!e132xs_eval_affine3_range(mid_start, in_start, val, d_o, d_y, d_x,
			&wr, &rbw, &mid_wr, &mid_rbw, g4, g6, &rset, 1, 3u, &cyc_mid_hdr))
		return;
	if (val[13] != 0u || d_o[13] != 0u || d_y[13] != 0u || d_o[14] != 0u || d_y[14] != 0u) return;
	INT32 tile_w = (INT32)val[14];
	if (tile_w < 1 || tile_w > 320) return;
	d_x[13] = 1u;

	UINT32 in_wr = 0u, in_rbw = 0u;
	if (!e132xs_eval_affine3_range(in_start, ldhu_pc, val, d_o, d_y, d_x,
			&wr, &rbw, &in_wr, &in_rbw, g4, g6, &rset, 0, 0u, &cyc_in_body))
		return;
	mid_rbw |= (in_rbw & ~mid_wr);
	mid_wr |= in_wr;

	/* Verify induction variables and contiguous 16-bit x stride */
	if (val[13] != 1u || d_o[13] != 0u || d_y[13] != 0u || d_x[13] != 1u) return;
	if (val[6]  != 1u || d_o[6]  != 0u || d_y[6]  != 0u || d_x[6]  != 1u) return;
	if (d_x[11] != 2u || d_x[12] != 2u) return;

	/* Verify mid_ftr reload of L7 matches invariant tile_h */
	if (mf_reload_is_mem) {
		UINT32 dd = DD(mf_reload_dis);
		INT32 off = (INT32)(mf_reload_dis & 0x0fffu);
		if (S_BIT_CONST(mf_reload_dis)) off |= (INT32)0xfffff000u;
		UINT32 a = g4 + (UINT32)(off & ~1);
		UINT32 loaded;
		if (dd == 2u) {
			loaded = READ_HW(a);
			if (off & 1) loaded |= (loaded & 0x8000u) ? 0xffff0000u : 0u;
			if (!e132xs_read_set_add(&rset, a, 2u)) return;
		} else if (dd == 3u && (off & 3) == 0) {
			loaded = READ_W(a);
			if (!e132xs_read_set_add(&rset, a, 4u)) return;
		} else {
			return;
		}
		if ((INT32)loaded != tile_h) return;
	} else {
		if ((INT32)val[mf_reload_reg] != tile_h || d_o[mf_reload_reg] != 0u ||
			d_y[mf_reload_reg] != 0u || d_x[mf_reload_reg] != 0u) return;
	}

	/* For Pattern 3 footer (ADDI Lo,1; MOV L7,Lo; <expr into L6>; CMP L7,L6; BN32),
	 * prove the limit expression in L6 is loop-invariant and equals outer_lim. */
	UINT32 ftr_val[16], ftr_wr = 0u;
	if (ftr_mode == 3) {
		UINT32 ftr_do[16], ftr_dy[16], ftr_dx[16];
		for (UINT32 k = 0u; k < 16u; k++) {
			ftr_val[k] = val[k]; ftr_do[k] = d_o[k]; ftr_dy[k] = d_y[k]; ftr_dx[k] = d_x[k];
		}
		UINT32 ftr_rbw = 0u;
		INT32 ftr_eval_cyc = 0;
		if (!e132xs_eval_affine3_range(of + 4u, bn_out_pc - 2u, ftr_val, ftr_do, ftr_dy, ftr_dx,
				&ftr_wr, &ftr_rbw, NULL, NULL, g4, g6, &rset, 0, 0u, &ftr_eval_cyc))
			return;
		if ((INT32)ftr_val[6] != outer_lim || ftr_do[6] != 0u || ftr_dy[6] != 0u || ftr_dx[6] != 0u)
			return;
		if (ftr_wr & (1u << outer_reg)) return;
		cyc_out_ftr = 1 + 1 + ftr_eval_cyc + 1 + 2;
	}

	/* Prove zero hidden loop-carried register dependencies across x, y, and outer loops */
	if ((in_wr & in_rbw) != (1u << 13)) return;
	if ((mid_wr & mid_rbw) & ~((1u << 7) | (1u << 15))) return;
	UINT32 out_all_wr = wr | ftr_wr | (1u << outer_reg) | (1u << 6) | (1u << 7) | (1u << 15);
	if (ftr_mode == 1) out_all_wr |= (1u << lim_reg);
	if (has_mod_guard) out_all_wr |= (1u << 8);
	if ((out_all_wr & rbw) & ~(1u << outer_reg)) return;

	/* Exact cycle count for one drawn (and optional skipped) outer iteration */
	INT32 draw_iter_cyc_1 = (has_mod_guard ? 45 : 0)
		+ cyc_out_hdr
		+ tile_h * (cyc_mid_hdr + tile_w * (cyc_in_body + 3) + (2 * tile_w - 1) + 4)
		+ (2 * tile_h - 1)
		+ cyc_out_ftr;
	INT32 draw_cyc = draw_iter_cyc_1 * (INT32)m_clock_cycles_1;
	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc) avail_cyc = timer_rem;

	INT32 n = 0;
	INT32 used_cyc = 0;
	INT32 first_draw_o = -1, last_draw_o = -1;
	if (!has_mod_guard) {
		INT32 max_it = avail_cyc / draw_cyc;
		if (max_it <= 0) return;
		n = (rem_outer > (INT64)max_it) ? max_it : (INT32)rem_outer;
		used_cyc = n * draw_cyc;
		first_draw_o = 0;
		last_draw_o = n - 1;
	} else {
		INT32 skip_cyc = (46 + cyc_out_ftr) * (INT32)m_clock_cycles_1;
		INT32 max_o = (rem_outer > 4096) ? 4096 : (INT32)rem_outer;
		for (INT32 o = 0; o < max_o; o++) {
			INT32 is_draw = (((outer_cur + o) % div_val) == 0) ? 1 : 0;
			INT32 c = is_draw ? draw_cyc : skip_cyc;
			if (used_cyc + c > avail_cyc) break;
			used_cyc += c;
			if (is_draw) {
				if (first_draw_o < 0) first_draw_o = o;
				last_draw_o = o;
			}
			n = o + 1;
		}
		if (n <= 0) return;
	}

	UINT16 last_px = 0u;
	if (first_draw_o >= 0) {
		/* Verify src & dst bounding boxes over [first_draw_o..last_draw_o] have no wrap or aliasing */
		INT64 ds_o = (INT64)(INT32)d_o[11], ds_y = (INT64)(INT32)d_y[11];
		INT64 dd_o = (INT64)(INT32)d_o[12], dd_y = (INT64)(INT32)d_y[12];
		INT64 src_f = (INT64)val[11] + ds_o * first_draw_o;
		INT64 dst_f = (INT64)val[12] + dd_o * first_draw_o;
		INT64 xspan = (INT64)tile_w * 2;
		INT64 smin = src_f, smax = src_f + xspan;
		INT64 dmin = dst_f, dmax = dst_f + xspan;
		INT64 span_o = (INT64)(last_draw_o - first_draw_o);
		if (span_o > 0) {
			if (ds_o < 0) smin += ds_o * span_o; else smax += ds_o * span_o;
			if (dd_o < 0) dmin += dd_o * span_o; else dmax += dd_o * span_o;
		}
		if (tile_h > 1) {
			if (ds_y < 0) smin += ds_y * (tile_h - 1); else smax += ds_y * (tile_h - 1);
			if (dd_y < 0) dmin += dd_y * (tile_h - 1); else dmax += dd_y * (tile_h - 1);
		}
		if (smin < 0 || smax > 0x100000000LL || dmin < 0 || dmax > 0x100000000LL) return;
		if (e132xs_read_set_overlaps(&rset, dmin, dmax)) return;
		if (dmin < smax && dmax > smin) return;

		UINT32 src_o = val[11];
		UINT32 dst_o = val[12];
		UINT32 u_ds_o = d_o[11], u_ds_y = d_y[11];
		UINT32 u_dd_o = d_o[12], u_dd_y = d_y[12];
		for (INT32 o = 0; o < n; o++) {
			if (!has_mod_guard || ((outer_cur + o) % div_val) == 0) {
				UINT32 src_y = src_o;
				UINT32 dst_y = dst_o;
				for (INT32 y = 0; y < tile_h; y++) {
					UINT32 s = src_y;
					UINT32 d = dst_y;
					for (INT32 x = 0; x < tile_w; x++) {
						last_px = (UINT16)READ_HW(s);
						WRITE_HW(d, last_px);
						s += 2u;
						d += 2u;
					}
					src_y += u_ds_y;
					dst_y += u_dd_y;
				}
			}
			src_o += u_ds_o;
			dst_o += u_dd_o;
		}
	}

	if (last_draw_o >= 0) {
		for (UINT32 k = 0u; k < 16u; k++) {
			if (wr & (1u << k)) {
				m_local_regs[(fp + k) & 63u] = val[k]
					+ (UINT32)last_draw_o * d_o[k]
					+ (UINT32)(tile_h - 1) * d_y[k]
					+ (UINT32)(tile_w - 1) * d_x[k];
			}
		}
		m_local_regs[(fp + 11u) & 63u] = (UINT32)last_px;
		m_local_regs[(fp + 7u) & 63u] = (UINT32)tile_h;
		m_local_regs[(fp + 13u) & 63u] = (UINT32)tile_w;
		m_local_regs[(fp + 14u) & 63u] = (UINT32)tile_w;
		m_local_regs[(fp + 15u) & 63u] = (UINT32)tile_h;
	}
	if (has_mod_guard && ((outer_cur + n - 1) % div_val) != 0) {
		INT32 last_i = outer_cur + n - 1;
		m_local_regs[(fp + 4u) & 63u] = (UINT32)div_val;
		m_local_regs[(fp + 7u) & 63u] = (UINT32)(last_i % div_val);
		m_local_regs[(fp + 8u) & 63u] = (UINT32)(last_i / div_val);
	}

	UINT32 new_cur = (UINT32)(outer_cur + n * outer_step);
	m_local_regs[(fp + outer_reg) & 63u] = new_cur;
	if (ftr_mode == 1) {
		m_local_regs[(fp + 6u) & 63u] = new_cur;
		m_local_regs[(fp + lim_reg) & 63u] = (UINT32)outer_lim;
	} else {
		for (UINT32 k = 0u; k < 16u; k++) {
			if (ftr_wr & (1u << k))
				m_local_regs[(fp + k) & 63u] = ftr_val[k];
		}
		m_local_regs[(fp + 7u) & 63u] = new_cur;
		m_local_regs[(fp + 6u) & 63u] = (UINT32)outer_lim;
	}
	UINT64 cmp_tmp = (UINT64)new_cur - (UINT64)(UINT32)outer_lim;
	CHECK_VSUB((UINT32)outer_lim, new_cur, cmp_tmp);
	SET_Z(0);
	SET_N(1);
	SET_C(new_cur < (UINT32)outer_lim ? 1 : 0);
	SET_M(0);
	m_icount -= used_cyc;
}

static void e132xs_try_coalesce_stack_delay_loop(UINT32 tpc, INT32 timer_rem)
{
	/* Coalesce pure stack-counter busy-wait loop (e.g. for (volatile int i=0; i<=N; i++)):
	 *   LDW.D G4,L2,dis; CMPI L2,lim16; BLE +2; BR exit;
	 *   LDW.D G4,L3,dis; SUM L2,L3,1; MOV L3,L2; STW.D G4,L3,dis; BR -0x1c */
	if (READ_OP(tpc + 0u) != 0x9142u || READ_OP(tpc + 4u) != 0x6322u ||
		READ_OP(tpc + 8u) != 0xfa02u || READ_OP(tpc + 12u) != 0x9143u ||
		READ_OP(tpc + 16u) != 0x1b23u || READ_OP(tpc + 18u) != 0x0001u ||
		READ_OP(tpc + 20u) != 0x2732u || READ_OP(tpc + 22u) != 0x9943u)
		return;
	UINT16 dis = READ_OP(tpc + 2u);
	if (READ_OP(tpc + 14u) != dis || READ_OP(tpc + 24u) != dis) return;
	if (E_BIT(dis) || DD(dis) != 3u) return;
	INT32 off = (INT32)(dis & 0x0fffu);
	if (S_BIT_CONST(dis)) off |= (INT32)0xfffff000u;
	if ((off & 3) != 0) return;
	UINT32 lim = (UINT32)READ_OP(tpc + 6u);
	if (lim > 0x7fffu) return;

	UINT32 addr = m_global_regs[4] + (UINT32)off;
	if (mem[0][addr >> 12] == NULL) return;
	INT32 cur = (INT32)READ_W(addr);
	if (cur < 0 || cur > (INT32)lim) return;

	INT32 rem = (INT32)lim - cur + 1;
	INT32 iter_cyc = 10 * (INT32)m_clock_cycles_1;
	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc) avail_cyc = timer_rem;
	INT32 max_it = avail_cyc / iter_cyc;
	if (max_it <= 0) return;
	INT32 n = (rem > max_it) ? max_it : rem;

	UINT32 cur_new = (UINT32)(cur + n);
	WRITE_W(addr, cur_new);
	UINT32 fp = GET_FP;
	m_local_regs[(fp + 2u) & 63u] = cur_new;
	m_local_regs[(fp + 3u) & 63u] = cur_new;
	SET_Z(0);
	SET_N(0);
	SET_C(0);
	SET_V(0);
	SET_M(0);
	m_icount -= n * iter_cyc;
}

static void e132xs_try_coalesce_1bpp_glyph(UINT32 tpc, INT32 timer_rem)
{
	/* Coalesce 8x8 1bpp text/glyph blitter (inner BNE -0x1a + outer BNE -0x2a):
	 *   tpc-8: LDBU.N L2,L9,1; SHLI L9,24; MOVI L7,8;
	 *   tpc+0: SHLI L9,1; BNC +6; STHU.N L1,L3,2; BR +0xc;
	 *          CMPI L4,1; BN +6; STHU.N L1,L4,2; BR +2; ADDI L1,2;
	 *          ADDI L7,-1; BNE -0x1a; ADDI L1,stride; ADDI L8,-1; BNE -0x2a */
	if (tpc < 8u ||
		READ_OP(tpc - 8u) != 0x9729u || READ_OP(tpc - 6u) != 0x1001u ||
		READ_OP(tpc - 4u) != 0xab98u || READ_OP(tpc - 2u) != 0x6678u ||
		READ_OP(tpc + 0u) != 0xaa91u || READ_OP(tpc + 2u) != 0xf506u ||
		READ_OP(tpc + 4u) != 0x9f13u || READ_OP(tpc + 6u) != 0x2002u ||
		READ_OP(tpc + 8u) != 0xfc0cu || READ_OP(tpc + 10u) != 0x6241u ||
		READ_OP(tpc + 12u) != 0xf806u || READ_OP(tpc + 14u) != 0x9f14u ||
		READ_OP(tpc + 16u) != 0x2002u || READ_OP(tpc + 18u) != 0xfc02u ||
		READ_OP(tpc + 20u) != 0x6a12u || READ_OP(tpc + 22u) != 0x6b7fu ||
		READ_OP(tpc + 24u) != 0xf367u || READ_OP(tpc + 26u) != 0x6b12u ||
		READ_OP(tpc + 30u) != 0x6b8fu || READ_OP(tpc + 32u) != 0xf357u)
		return;

	UINT32 stride = (UINT32)READ_OP(tpc + 28u);
	UINT32 fp = GET_FP;
	UINT32 dst = m_local_regs[(fp + 1u) & 63u];
	UINT32 src = m_local_regs[(fp + 2u) & 63u];
	UINT32 fg  = m_local_regs[(fp + 3u) & 63u];
	UINT32 bg  = m_local_regs[(fp + 4u) & 63u];
	UINT32 rem_x = m_local_regs[(fp + 7u) & 63u];
	UINT32 rem_y = m_local_regs[(fp + 8u) & 63u];
	UINT32 bits  = m_local_regs[(fp + 9u) & 63u];
	if (rem_x < 1u || rem_x > 8u || rem_y < 1u || rem_y > 8u) return;
	if (rem_y == 1u && rem_x <= 1u) return;

	/* Verify dst and src spans do not wrap 32-bit space or alias each other */
	UINT64 dst_end = (UINT64)dst + (UINT64)rem_x * 2u + (UINT64)(rem_y - 1u) * (16u + (UINT64)stride);
	UINT64 src_end = (UINT64)src + (UINT64)(rem_y - 1u);
	if (dst_end > 0x100000000ULL || src_end > 0x100000000ULL) return;
	if (rem_y > 1u && (UINT64)dst < src_end && dst_end > (UINT64)src) return;

	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc) avail_cyc = timer_rem;
	INT32 cyc1 = (INT32)m_clock_cycles_1;
	INT32 bg_opaque = ((INT32)bg >= 1) ? 1 : 0;
	INT32 used_cyc = 0;

	while (rem_y > 1u || rem_x > 1u) {
		UINT32 bit = bits >> 31;
		INT32 px_cyc;
		if (bit) px_cyc = (rem_x > 1u) ? 8 : 7;
		else if (bg_opaque) px_cyc = (rem_x > 1u) ? 11 : 10;
		else px_cyc = (rem_x > 1u) ? 10 : 9;
		if (rem_x == 1u) px_cyc += 7;
		INT32 step_cyc = px_cyc * cyc1;
		if (used_cyc + step_cyc > avail_cyc) break;

		bits <<= 1;
		if (bit) {
			WRITE_HW(dst, (UINT16)fg);
		} else if (bg_opaque) {
			WRITE_HW(dst, (UINT16)bg);
		}
		dst += 2u;
		rem_x--;
		if (rem_x == 0u) {
			dst += stride;
			rem_y--;
			bits = ((UINT32)READ_B(src)) << 24;
			src += 1u;
			rem_x = 8u;
		}
		used_cyc += step_cyc;
	}

	if (used_cyc > 0) {
		m_local_regs[(fp + 1u) & 63u] = dst;
		m_local_regs[(fp + 2u) & 63u] = src;
		m_local_regs[(fp + 7u) & 63u] = rem_x;
		m_local_regs[(fp + 8u) & 63u] = rem_y;
		m_local_regs[(fp + 9u) & 63u] = bits;
		SET_M(0);
		m_icount -= used_cyc;
	}
}

static void e132xs_try_coalesce_byte_memcpy(UINT32 tpc, INT32 timer_rem)
{
	/* Coalesce exact 7-insn byte-by-byte memcpy loop:
	 *   LDBS.D L1,L5,0; ADDI L6,1; STBS.D L0,L5,0; ADDI L0,1; ADDI L1,1; CMP L6,L2; BC -0x12 */
	if (READ_OP(tpc + 0u) != 0x9315u || READ_OP(tpc + 2u) != 0x0000u ||
		READ_OP(tpc + 4u) != 0x6a61u || READ_OP(tpc + 6u) != 0x9b05u ||
		READ_OP(tpc + 8u) != 0x0000u || READ_OP(tpc + 10u) != 0x6a01u ||
		READ_OP(tpc + 12u) != 0x6a11u || READ_OP(tpc + 14u) != 0x2362u ||
		READ_OP(tpc + 16u) != 0xf46fu)
		return;

	UINT32 fp = GET_FP;
	UINT32 dst = m_local_regs[(fp + 0u) & 63u];
	UINT32 src = m_local_regs[(fp + 1u) & 63u];
	UINT32 lim = m_local_regs[(fp + 2u) & 63u];
	UINT32 cur = m_local_regs[(fp + 6u) & 63u];
	if (cur >= lim) return;
	UINT32 rem = lim - cur;
	if (rem <= 1u) return;
	UINT32 rem_iters = rem - 1u;

	INT32 iter_cyc = 8 * (INT32)m_clock_cycles_1;
	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc) avail_cyc = timer_rem;
	INT32 max_it = avail_cyc / iter_cyc;
	if (max_it <= 0) return;
	UINT32 n = (rem_iters > (UINT32)max_it) ? (UINT32)max_it : rem_iters;

	if ((UINT64)dst + (UINT64)n > 0x100000000ULL || (UINT64)src + (UINT64)n > 0x100000000ULL)
		return;

	UINT8 last_b = 0u;
	for (UINT32 i = 0u; i < n; i++) {
		last_b = READ_B(src);
		WRITE_B(dst, last_b);
		src += 1u;
		dst += 1u;
	}

	UINT32 new_cur = cur + n;
	m_local_regs[(fp + 0u) & 63u] = dst;
	m_local_regs[(fp + 1u) & 63u] = src;
	m_local_regs[(fp + 5u) & 63u] = (UINT32)(INT32)(INT8)last_b;
	m_local_regs[(fp + 6u) & 63u] = new_cur;
	UINT64 cmp_tmp = (UINT64)new_cur - (UINT64)lim;
	CHECK_VSUB(lim, new_cur, cmp_tmp);
	SET_Z(0);
	SET_N(((INT32)new_cur < (INT32)lim) ? 1 : 0);
	SET_C(1);
	SET_M(0);
	m_icount -= (INT32)n * iter_cyc;
}

static void e132xs_try_coalesce_affine_tile_y(UINT32 mid_start, UINT32 bn_mid_pc, INT32 timer_rem)
{
	/* Self-proving coalescer for the middle tile-Y loop (L15 < L7) of 3-level mosaic/tile copies,
	 * covering medium/large tiles where a full outer tile exceeds one slice budget. */
	UINT32 ldhu_pc = 0u;
	UINT32 mf_reload_is_mem = 0u;
	UINT32 mf_reload_reg = 0u;
	UINT16 mf_reload_dis = 0u;
	if (READ_OP(bn_mid_pc - 8u) == 0x6af1u && READ_OP(bn_mid_pc - 6u) == 0x276fu &&
		(READ_OP(bn_mid_pc - 4u) & 0xfff0u) == 0x2770u) {
		mf_reload_reg = READ_OP(bn_mid_pc - 4u) & 15u;
		ldhu_pc = bn_mid_pc - 20u;
	} else if (READ_OP(bn_mid_pc - 10u) == 0x6af1u && READ_OP(bn_mid_pc - 8u) == 0x276fu &&
		READ_OP(bn_mid_pc - 6u) == 0x9147u) {
		mf_reload_is_mem = 1u;
		mf_reload_dis = READ_OP(bn_mid_pc - 4u);
		if (E_BIT(mf_reload_dis)) return;
		ldhu_pc = bn_mid_pc - 22u;
	} else {
		return;
	}

	if (ldhu_pc <= mid_start) return;
	if (READ_OP(ldhu_pc) != 0x93bbu || READ_OP(ldhu_pc + 2u) != 0x2000u ||
		READ_OP(ldhu_pc + 4u) != 0x9bcbu || READ_OP(ldhu_pc + 6u) != 0x2000u ||
		READ_OP(ldhu_pc + 8u) != 0x236eu)
		return;
	UINT16 bn_in = READ_OP(ldhu_pc + 10u);
	if ((bn_in & 0xff81u) != 0xf801u) return;
	INT32 rel_in = (INT32)((bn_in & 0x7eu) | 0xffffff80u);
	UINT32 in_start = (ldhu_pc + 12u) + (UINT32)rel_in;
	if (in_start <= mid_start || in_start >= ldhu_pc) return;

	UINT32 fp = GET_FP;
	INT32 cur_y = (INT32)m_local_regs[(fp + 15u) & 63u];
	INT32 lim_y = (INT32)m_local_regs[(fp + 7u) & 63u];
	if (cur_y >= lim_y - 1) return;
	INT32 rem_y = lim_y - cur_y - 1;

	UINT32 val[16], d_o[16], d_y[16], d_x[16];
	for (UINT32 k = 0u; k < 16u; k++) {
		val[k] = m_local_regs[(fp + k) & 63u];
		d_o[k] = 0u; d_y[k] = 0u; d_x[k] = 0u;
	}
	d_y[15] = 1u;

	UINT32 g4 = m_global_regs[4];
	UINT32 g6 = m_global_regs[6];
	UINT32 wr = 0u, rbw = 0u;
	struct e132xs_read_set rset;
	rset.n = 0;
	INT32 cyc_mid_hdr = 0, cyc_in_body = 0;

	if (!e132xs_eval_affine3_range(mid_start, in_start, val, d_o, d_y, d_x,
			&wr, &rbw, NULL, NULL, g4, g6, &rset, 1, 3u, &cyc_mid_hdr))
		return;
	if (val[13] != 0u || d_y[13] != 0u || d_y[14] != 0u) return;
	INT32 tile_w = (INT32)val[14];
	if (tile_w < 1 || tile_w > 320) return;
	d_x[13] = 1u;

	UINT32 in_wr = 0u, in_rbw = 0u;
	if (!e132xs_eval_affine3_range(in_start, ldhu_pc, val, d_o, d_y, d_x,
			&wr, &rbw, &in_wr, &in_rbw, g4, g6, &rset, 0, 0u, &cyc_in_body))
		return;

	if (val[13] != 1u || d_y[13] != 0u || d_x[13] != 1u) return;
	if (val[6]  != 1u || d_y[6]  != 0u || d_x[6]  != 1u) return;
	if (d_x[11] != 2u || d_x[12] != 2u) return;

	if (mf_reload_is_mem) {
		UINT32 dd = DD(mf_reload_dis);
		INT32 off = (INT32)(mf_reload_dis & 0x0fffu);
		if (S_BIT_CONST(mf_reload_dis)) off |= (INT32)0xfffff000u;
		UINT32 a = g4 + (UINT32)(off & ~1);
		UINT32 loaded;
		if (dd == 2u) {
			loaded = READ_HW(a);
			if (off & 1) loaded |= (loaded & 0x8000u) ? 0xffff0000u : 0u;
			if (!e132xs_read_set_add(&rset, a, 2u)) return;
		} else if (dd == 3u && (off & 3) == 0) {
			loaded = READ_W(a);
			if (!e132xs_read_set_add(&rset, a, 4u)) return;
		} else {
			return;
		}
		if ((INT32)loaded != lim_y) return;
	} else {
		if ((INT32)val[mf_reload_reg] != lim_y || d_y[mf_reload_reg] != 0u || d_x[mf_reload_reg] != 0u)
			return;
	}

	if ((in_wr & in_rbw) != (1u << 13)) return;
	UINT32 mid_all_wr = wr | (1u << 6) | (1u << 7) | (1u << 15);
	if ((mid_all_wr & rbw) & ~((1u << 7) | (1u << 15))) return;

	INT32 iter_cyc_1 = cyc_mid_hdr + tile_w * (cyc_in_body + 3) + (2 * tile_w - 1) + 6;
	INT32 iter_cyc = iter_cyc_1 * (INT32)m_clock_cycles_1;
	INT32 avail_cyc = m_icount;
	if (timer_rem < avail_cyc) avail_cyc = timer_rem;
	INT32 max_it = avail_cyc / iter_cyc;
	if (max_it <= 0) return;
	INT32 n = (rem_y > max_it) ? max_it : rem_y;

	INT64 src0 = (INT64)val[11];
	INT64 dst0 = (INT64)val[12];
	INT64 ds_y = (INT64)(INT32)d_y[11];
	INT64 dd_y = (INT64)(INT32)d_y[12];
	INT64 xspan = (INT64)tile_w * 2;
	INT64 smin = src0, smax = src0 + xspan;
	INT64 dmin = dst0, dmax = dst0 + xspan;
	if (n > 1) {
		if (ds_y < 0) smin += ds_y * (n - 1); else smax += ds_y * (n - 1);
		if (dd_y < 0) dmin += dd_y * (n - 1); else dmax += dd_y * (n - 1);
	}
	if (smin < 0 || smax > 0x100000000LL || dmin < 0 || dmax > 0x100000000LL) return;
	if (e132xs_read_set_overlaps(&rset, dmin, dmax)) return;
	if (dmin < smax && dmax > smin) return;

	UINT32 src_y = val[11];
	UINT32 dst_y = val[12];
	UINT32 u_ds_y = d_y[11];
	UINT32 u_dd_y = d_y[12];
	for (INT32 y = 0; y < n; y++) {
		UINT32 s = src_y;
		UINT32 d = dst_y;
		for (INT32 x = 0; x < tile_w; x++) {
			WRITE_HW(d, (UINT16)READ_HW(s));
			s += 2u;
			d += 2u;
		}
		src_y += u_ds_y;
		dst_y += u_dd_y;
	}

	UINT32 new_y = (UINT32)(cur_y + n);
	m_local_regs[(fp + 15u) & 63u] = new_y;
	m_local_regs[(fp + 6u) & 63u] = new_y;
	m_local_regs[(fp + 7u) & 63u] = (UINT32)lim_y;
	m_local_regs[(fp + 13u) & 63u] = (UINT32)tile_w;
	m_local_regs[(fp + 14u) & 63u] = (UINT32)tile_w;
	UINT64 cmp_tmp = (UINT64)new_y - (UINT64)(UINT32)lim_y;
	CHECK_VSUB((UINT32)lim_y, new_y, cmp_tmp);
	SET_Z(0);
	SET_N(1);
	SET_C(new_y < (UINT32)lim_y ? 1 : 0);
	SET_M(0);
	m_icount -= n * iter_cyc;
}

INT32 E132XSRun(INT32 cycles)
{
	if (sleep_until_int) {
		return E132XSIdle(cycles);
	}

	m_icount = cycles;
	n_cycles = m_icount;

	if (m_intblock < 0)
		m_intblock = 0;

	check_interrupts();

	INT32 t_icount;

	end_run = 0;

	do
	{
		t_icount = m_icount;

		UINT32 oldh = SR & 0x00000020;

		PPC = PC;   /* copy PC to previous PC */

		OP = READ_OP(PC);
		PC += 2;

		m_instruction_length = 1;

		switch (OP >> 8)
		{
			case 0x00: op00(); break;
			case 0x01: op01(); break;
			case 0x02: op02(); break;
			case 0x03: op03(); break;
			case 0x04: op04(); break;
			case 0x05: op05(); break;
			case 0x06: op06(); break;
			case 0x07: op07(); break;
			case 0x08: op08(); break;
			case 0x09: op09(); break;
			case 0x0a: op0a(); break;
			case 0x0b: op0b(); break;
			case 0x0c: op0c(); break;
			case 0x0d: op0d(); break;
			case 0x0e: op0e(); break;
			case 0x0f: op0f(); break;
			case 0x10: op10(); break;
			case 0x11: op11(); break;
			case 0x12: op12(); break;
			case 0x13: op13(); break;
			case 0x14: op14(); break;
			case 0x15: op15(); break;
			case 0x16: op16(); break;
			case 0x17: op17(); break;
			case 0x18: op18(); break;
			case 0x19: op19(); break;
			case 0x1a: op1a(); break;
			case 0x1b: op1b(); break;
			case 0x1c: op1c(); break;
			case 0x1d: op1d(); break;
			case 0x1e: op1e(); break;
			case 0x1f: op1f(); break;
			case 0x20: op20(); break;
			case 0x21: op21(); break;
			case 0x22: op22(); break;
			case 0x23:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					UINT32 fp = GET_FP;
					UINT32 dv = m_local_regs[(((OP >> 4) & 15) + fp) & 63];
					UINT32 sv = m_local_regs[((OP & 15) + fp) & 63];
					UINT64 tmp = (UINT64)dv - (UINT64)sv;
					CHECK_VSUB(sv, dv, tmp);
					SET_Z(dv == sv ? 1 : 0);
					SET_N((INT32)dv < (INT32)sv ? 1 : 0);
					SET_C(dv < sv ? 1 : 0);
					m_icount -= m_clock_cycles_1;
				} else { op23(); }
				break;
			case 0x24: op24(); break;
			case 0x25: op25(); break;
			case 0x26: op26(); break;
			case 0x27:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY && !GET_H, 1)) {
					UINT32 fp = GET_FP;
					UINT32 sv = m_local_regs[((OP & 15) + fp) & 63];
					m_local_regs[(((OP >> 4) & 15) + fp) & 63] = sv;
					SET_Z(sv == 0 ? 1 : 0);
					SET_N(SIGN_BIT(sv));
					m_icount -= m_clock_cycles_1;
				} else { op27(); }
				break;
			case 0x28: op28(); break;
			case 0x29: op29(); break;
			case 0x2a: op2a(); break;
			case 0x2b:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					UINT32 fp = GET_FP;
					UINT32 di = (((OP >> 4) & 15) + fp) & 63;
					UINT32 dv = m_local_regs[di];
					UINT32 sv = m_local_regs[((OP & 15) + fp) & 63];
					UINT64 tmp = (UINT64)sv + (UINT64)dv;
					CHECK_C(tmp);
					CHECK_VADD(sv, dv, tmp);
					UINT32 res = sv + dv;
					m_local_regs[di] = res;
					SET_Z(res == 0 ? 1 : 0);
					SET_N(SIGN_BIT(res));
					m_icount -= m_clock_cycles_1;
				} else { op2b(); }
				break;
			case 0x2c: op2c(); break;
			case 0x2d: op2d(); break;
			case 0x2e: op2e(); break;
			case 0x2f: op2f(); break;
			case 0x30: op30(); break;
			case 0x31: op31(); break;
			case 0x32: op32(); break;
			case 0x33: op33(); break;
			case 0x34: op34(); break;
			case 0x35: op35(); break;
			case 0x36: op36(); break;
			case 0x37: op37(); break;
			case 0x38: op38(); break;
			case 0x39: op39(); break;
			case 0x3a: op3a(); break;
			case 0x3b: op3b(); break;
			case 0x3c: op3c(); break;
			case 0x3d: op3d(); break;
			case 0x3e: op3e(); break;
			case 0x3f:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					UINT32 fp = GET_FP;
					UINT32 di = (((OP >> 4) & 15) + fp) & 63;
					UINT32 res = m_local_regs[di] ^ m_local_regs[((OP & 15) + fp) & 63];
					m_local_regs[di] = res;
					SET_Z(res == 0 ? 1 : 0);
					m_icount -= m_clock_cycles_1;
				} else { op3f(); }
				break;
			case 0x40: op40(); break;
			case 0x41: op41(); break;
			case 0x42: op42(); break;
			case 0x43: op43(); break;
			case 0x44: op44(); break;
			case 0x45: op45(); break;
			case 0x46: op46(); break;
			case 0x47: op47(); break;
			case 0x48: op48(); break;
			case 0x49: op49(); break;
			case 0x4a: op4a(); break;
			case 0x4b:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					UINT32 fp = GET_FP;
					UINT32 di = (((OP >> 4) & 15) + fp) & 63;
					UINT32 dv = m_local_regs[di];
					UINT32 sv = m_local_regs[((OP & 15) + fp) & 63];
					UINT64 tmp = (UINT64)dv - (UINT64)sv;
					CHECK_C(tmp);
					CHECK_VSUB(sv, dv, tmp);
					UINT32 res = dv - sv;
					m_local_regs[di] = res;
					SET_Z(res == 0 ? 1 : 0);
					SET_N(SIGN_BIT(res));
					m_icount -= m_clock_cycles_1;
				} else { op4b(); }
				break;
			case 0x4c: op4c(); break;
			case 0x4d: op4d(); break;
			case 0x4e: op4e(); break;
			case 0x4f: op4f(); break;
			case 0x50: op50(); break;
			case 0x51: op51(); break;
			case 0x52: op52(); break;
			case 0x53: op53(); break;
			case 0x54: op54(); break;
			case 0x55: op55(); break;
			case 0x56: op56(); break;
			case 0x57: op57(); break;
			case 0x58: op58(); break;
			case 0x59: op59(); break;
			case 0x5a: op5a(); break;
			case 0x5b: op5b(); break;
			case 0x5c: op5c(); break;
			case 0x5d: op5d(); break;
			case 0x5e: op5e(); break;
			case 0x5f: op5f(); break;
			case 0x60: op60(); break;
			case 0x61: op61(); break;
			case 0x62:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					UINT32 fp = GET_FP;
					UINT32 dv = m_local_regs[(((OP >> 4) & 15) + fp) & 63];
					UINT32 imm = OP & 15;
					UINT64 tmp = (UINT64)dv - (UINT64)imm;
					CHECK_VSUB(imm, dv, tmp);
					SET_Z(dv == imm ? 1 : 0);
					SET_N((INT32)dv < (INT32)imm ? 1 : 0);
					SET_C(dv < imm ? 1 : 0);
					m_icount -= m_clock_cycles_1;
				} else { op62(); }
				break;
			case 0x63: op63(); break;
			case 0x64: op64(); break;
			case 0x65: op65(); break;
			case 0x66: op66(); break;
			case 0x67: op67(); break;
			case 0x68: op68(); break;
			case 0x69: op69(); break;
			case 0x6a:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY && (OP & 15) != 0, 1)) {
					UINT32 fp = GET_FP;
					UINT32 di = (((OP >> 4) & 15) + fp) & 63;
					UINT32 dv = m_local_regs[di];
					UINT32 imm = OP & 15;
					UINT64 tmp = (UINT64)imm + (UINT64)dv;
					CHECK_C(tmp);
					CHECK_VADD(imm, dv, tmp);
					UINT32 res = imm + dv;
					m_local_regs[di] = res;
					SET_Z(res == 0 ? 1 : 0);
					SET_N(SIGN_BIT(res));
					m_icount -= m_clock_cycles_1;
				} else { op6a(); }
				break;
			case 0x6b:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY && (OP & 15) > 3, 1)) {
					UINT32 fp = GET_FP;
					UINT32 di = (((OP >> 4) & 15) + fp) & 63;
					UINT32 dv = m_local_regs[di];
					UINT32 imm = (UINT32)immediate_values[0x10 + (OP & 15)];
					UINT64 tmp = (UINT64)imm + (UINT64)dv;
					CHECK_C(tmp);
					CHECK_VADD(imm, dv, tmp);
					UINT32 res = imm + dv;
					m_local_regs[di] = res;
					SET_Z(res == 0 ? 1 : 0);
					SET_N(SIGN_BIT(res));
					m_icount -= m_clock_cycles_1;
				} else { op6b(); }
				break;
			case 0x6c: op6c(); break;
			case 0x6d: op6d(); break;
			case 0x6e: op6e(); break;
			case 0x6f: op6f(); break;
			case 0x70: op70(); break;
			case 0x71: op71(); break;
			case 0x72: op72(); break;
			case 0x73: op73(); break;
			case 0x74: op74(); break;
			case 0x75: op75(); break;
			case 0x76: op76(); break;
			case 0x77: op77(); break;
			case 0x78: op78(); break;
			case 0x79: op79(); break;
			case 0x7a: op7a(); break;
			case 0x7b: op7b(); break;
			case 0x7c: op7c(); break;
			case 0x7d: op7d(); break;
			case 0x7e: op7e(); break;
			case 0x7f: op7f(); break;
			case 0x80: op80(); break;
			case 0x81: op81(); break;
			case 0x82: op82(); break;
			case 0x83: op83(); break;
			case 0x84: op84(); break;
			case 0x85: op85(); break;
			case 0x86: op86(); break;
			case 0x87: op87(); break;
			case 0x88: op88(); break;
			case 0x89: op89(); break;
			case 0x8a: op8a(); break;
			case 0x8b: op8b(); break;
			case 0x8c: op8c(); break;
			case 0x8d: op8d(); break;
			case 0x8e: op8e(); break;
			case 0x8f: op8f(); break;
			case 0x90: op90(); break;
			case 0x91: op91(); break;
			case 0x92: op92(); break;
			case 0x93: op93(); break;
			case 0x94: op94(); break;
			case 0x95: op95(); break;
			case 0x96: op96(); break;
			case 0x97: op97(); break;
			case 0x98: op98(); break;
			case 0x99: op99(); break;
			case 0x9a: op9a(); break;
			case 0x9b: op9b(); break;
			case 0x9c: op9c(); break;
			case 0x9d: op9d(); break;
			case 0x9e: op9e(); break;
			case 0x9f: op9f(); break;
			case 0xa0: opa0(); break;
			case 0xa1: opa1(); break;
			case 0xa2:
			case 0xa3:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					UINT32 fp = GET_FP;
					UINT32 di = (((OP >> 4) & 15) + fp) & 63;
					UINT32 nv = ((OP & 0x100) >> 4) | (OP & 15);
					UINT32 val = m_local_regs[di];
					SET_C(nv ? ((val >> (nv - 1)) & 1) : 0);
					val >>= nv;
					m_local_regs[di] = val;
					SET_Z(val == 0 ? 1 : 0);
					SET_N(SIGN_BIT(val));
					m_icount -= m_clock_cycles_1;
				} else if ((OP >> 8) == 0xa2) { opa2(); } else { opa3(); }
				break;
			case 0xa4: opa4(); break;
			case 0xa5: opa5(); break;
			case 0xa6: opa6(); break;
			case 0xa7: opa7(); break;
			case 0xa8: opa8(); break;
			case 0xa9: opa9(); break;
			case 0xaa:
			case 0xab:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					UINT32 fp = GET_FP;
					UINT32 di = (((OP >> 4) & 15) + fp) & 63;
					UINT32 nv = ((OP & 0x100) >> 4) | (OP & 15);
					UINT32 val = m_local_regs[di];
					SET_C(nv ? (((val << (nv - 1)) & 0x80000000u) ? 1 : 0) : 0);
					UINT64 mask = ((((UINT64)1) << (32 - nv)) - 1) ^ 0xffffffffULL;
					UINT32 val2 = val << nv;
					SET_V((((val & mask) && !(val2 & 0x80000000u)) || (((val & mask) ^ mask) && (val2 & 0x80000000u))) ? 1 : 0);
					m_local_regs[di] = val2;
					SET_Z(val2 == 0 ? 1 : 0);
					SET_N(SIGN_BIT(val2));
					m_icount -= m_clock_cycles_1;
				} else if ((OP >> 8) == 0xaa) { opaa(); } else { opab(); }
				break;
			case 0xac: opac(); break;
			case 0xad: opad(); break;
			case 0xae: opae(); break;
			case 0xaf: opaf(); break;
			case 0xb0: opb0(); break;
			case 0xb1: opb1(); break;
			case 0xb2: opb2(); break;
			case 0xb3: opb3(); break;
			case 0xb4: opb4(); break;
			case 0xb5: opb5(); break;
			case 0xb6: opb6(); break;
			case 0xb7: opb7(); break;
			case 0xb8: opb8(); break;
			case 0xb9: opb9(); break;
			case 0xba: opba(); break;
			case 0xbb: opbb(); break;
			case 0xbc: opbc(); break;
			case 0xbd: opbd(); break;
			case 0xbe: opbe(); break;
			case 0xbf: opbf(); break;
			case 0xc0: opc0(); break;
			case 0xc1: opc1(); break;
			case 0xc2: opc2(); break;
			case 0xc3: opc3(); break;
			case 0xc4: opc4(); break;
			case 0xc5: opc5(); break;
			case 0xc6: opc6(); break;
			case 0xc7: opc7(); break;
			case 0xc8: opc8(); break;
			case 0xc9: opc9(); break;
			case 0xca: opca(); break;
			case 0xcb: opcb(); break;
			case 0xcc: opcc(); break;
			case 0xcd: opcd(); break;
			case 0xce: opce(); break;
			case 0xcf: opcf(); break;
			case 0xd0: opd0(); break;
			case 0xd1: opd1(); break;
			case 0xd2: opd2(); break;
			case 0xd3: opd3(); break;
			case 0xd4: opd4(); break;
			case 0xd5: opd5(); break;
			case 0xd6: opd6(); break;
			case 0xd7: opd7(); break;
			case 0xd8: opd8(); break;
			case 0xd9: opd9(); break;
			case 0xda: opda(); break;
			case 0xdb: opdb(); break;
			case 0xdc: opdc(); break;
			case 0xdd: opdd(); break;
			case 0xde: opde(); break;
			case 0xdf: opdf(); break;
			case 0xe0: ope0(); break;
			case 0xe1: ope1(); break;
			case 0xe2: ope2(); break;
			case 0xe3: ope3(); break;
			case 0xe4: ope4(); break;
			case 0xe5: ope5(); break;
			case 0xe6: ope6(); break;
			case 0xe7: ope7(); break;
			case 0xe8: ope8(); break;
			case 0xe9: ope9(); break;
			case 0xea: opea(); break;
			case 0xeb: opeb(); break;
			case 0xec: opec(); break;
			case 0xed: oped(); break;
			case 0xee: opee(); break;
			case 0xef: opef(); break;
			case 0xf0: opf0(); break;
			case 0xf1: opf1(); break;
			case 0xf2:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY && !(OP & 0x80), 1)) {
					if (GET_Z) {
						INT32 rel = (OP & 0x7e) | ((OP & 1) ? 0xffffff80 : 0);
						PPC = PC; PC += rel; SET_M(0); m_icount -= m_clock_cycles_2;
					} else { m_icount -= m_clock_cycles_1; }
				} else { opf2(); }
				break;
			case 0xf3:
				opf3();
				if (__builtin_expect(OP == 0xf367u && PC == PPC - 0x1au && m_delay.delay_cmd == NO_DELAY && !oldh && !(GET_T && GET_P) && !m_intblock && !E132XSInterruptActive(), 0)) {
					INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
					e132xs_try_coalesce_1bpp_glyph(PC, tremain);
				}
				break;
			case 0xf4:
				opf4();
				if (__builtin_expect(OP == 0xf46fu && PC == PPC - 0x12u && m_delay.delay_cmd == NO_DELAY && !oldh && !(GET_T && GET_P) && !m_intblock && !E132XSInterruptActive(), 0)) {
					INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
					e132xs_try_coalesce_byte_memcpy(PC, tremain);
				}
				break;
			case 0xf5: opf5(); break;
			case 0xf6: opf6(); break;
			case 0xf7: opf7(); break;
			case 0xf8:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					INT32 rel;
					if (OP & 0x80) {
						UINT16 nxt = READ_OP(PC);
						PC += 2; m_instruction_length = 2;
						rel = ((OP & 0x7f) << 16) | (nxt & 0xfffe) | ((nxt & 1) ? 0xff800000 : 0);
					} else {
						rel = (OP & 0x7e) | ((OP & 1) ? 0xffffff80 : 0);
					}
					if (GET_N) {
						PPC = PC; PC += rel; SET_M(0); m_icount -= m_clock_cycles_2;
						if (__builtin_expect(rel <= -16 && !oldh && !(GET_T && GET_P) && !m_intblock && !E132XSInterruptActive(), 0)) {
							if (!(OP & 0x80)) {
								if (READ_OP(PPC - 4u) == 0x236eu && READ_OP(PPC - 8u) == 0x9bcbu) {
									INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
									e132xs_try_coalesce_affine_hw_copy(PC, PPC - 12u, tremain);
								} else if (READ_OP(PPC - 4u) == 0x2367u && rel <= -96) {
									INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
									e132xs_try_coalesce_affine_tile_y(PC, PPC - 2u, tremain);
								} else if (rel == -0x2c && READ_OP(PPC - 4u) == 0x2380u) {
									INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
									e132xs_try_coalesce_rom_checksum(PC, tremain);
								}
							} else if (rel >= -260 && rel <= -100) {
								INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
								e132xs_try_coalesce_affine_tile_row(PC, PPC - 4u, tremain);
							}
						}
					} else { m_icount -= m_clock_cycles_1; }
				} else { opf8(); }
				break;
			case 0xf9:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY && !(OP & 0x80), 1)) {
					if (!GET_N) {
						INT32 rel = (OP & 0x7e) | ((OP & 1) ? 0xffffff80 : 0);
						PPC = PC; PC += rel; SET_M(0); m_icount -= m_clock_cycles_2;
					} else { m_icount -= m_clock_cycles_1; }
				} else { opf9(); }
				break;
			case 0xfa:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY && !(OP & 0x80), 1)) {
					if (GET_N || GET_Z) {
						INT32 rel = (OP & 0x7e) | ((OP & 1) ? 0xffffff80 : 0);
						PPC = PC; PC += rel; SET_M(0); m_icount -= m_clock_cycles_2;
					} else { m_icount -= m_clock_cycles_1; }
				} else { opfa(); }
				break;
			case 0xfb: opfb(); break;
			case 0xfc:
				if (__builtin_expect(m_delay.delay_cmd == NO_DELAY, 1)) {
					INT32 rel;
					if (OP & 0x80) {
						UINT16 nxt = READ_OP(PC);
						PC += 2; m_instruction_length = 2;
						rel = ((OP & 0x7f) << 16) | (nxt & 0xfffe) | ((nxt & 1) ? 0xff800000 : 0);
					} else {
						rel = (OP & 0x7e) | ((OP & 1) ? 0xffffff80 : 0);
					}
					PPC = PC; PC += rel; SET_M(0); m_icount -= m_clock_cycles_2;
					if (__builtin_expect(rel == -0x88 && !oldh && !(GET_T && GET_P) && !m_intblock && !E132XSInterruptActive(), 0)) {
						INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
						e132xs_try_coalesce_rgb555_fade(PC, tremain);
					} else if (__builtin_expect(rel == -0x1c && !oldh && !(GET_T && GET_P) && !m_intblock && !E132XSInterruptActive(), 0)) {
						INT32 tremain = (timer_time > 0) ? (timer_time - (t_icount - m_icount) - 1) : 0x7fffffff;
						e132xs_try_coalesce_stack_delay_loop(PC, tremain);
					}
				} else { opfc(); }
				break;
			case 0xfd: opfd(); break;
			case 0xfe: opfe(); break;
			case 0xff: opff(); break;
		}

		/* clear the H state if it was previously set */
		SR ^= oldh;

		SET_ILC(m_instruction_length & 3);

		if (__builtin_expect(GET_T && GET_P && m_delay.delay_cmd == NO_DELAY, 0)) /* Not in a Delayed Branch instructions */
		{
			UINT32 addr = get_trap_addr(TRAPNO_TRACE_EXCEPTION);
			execute_exception(addr);
		}

		if (__builtin_expect(m_intblock > 0, 0)) {
			if (--m_intblock == 0)
				check_interrupts();
		}

		if (__builtin_expect(timer_time > 0, 0)) {
			timer_time -= t_icount - m_icount;
			if (timer_time <= 0) {
				timer_callback(timer_param);
			}
		}

	} while( m_icount > 0 && !end_run );

	cycles = n_cycles - m_icount;
	itotal_cycles += cycles;
	utotal_cycles += cycles;

	n_cycles = m_icount = 0;

	return cycles;
}

void E132XSRunEnd()
{
	end_run = 1;
}

void E132XSRunEndBurnAllCycles()
{
	m_icount = 0;
}

INT32 E132XSBurnCycles(INT32 cycles)
{
	m_icount -= cycles;
	return cycles;
}


