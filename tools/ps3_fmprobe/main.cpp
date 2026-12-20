/* Standalone Cell SDK 4.75 + PSGL 512MB Fastmem & Page-Fault Probe (T1-T6)
 * Verifies on real PS3 hardware (CFW / PS3HEN) AFTER PSGL initialization:
 *   T1: 512MB sys_mmapper_allocate_address + syscall 327 (enable_page_fault_notification)
 *       across 3 flag sets (1M+SPU_ALLOW, 1M, 64K)
 *   T2: Single 8MB physical mem_id dual-mapped at win+0x0C000000 and win+0x0C800000 (CV1000 mirror)
 *   T3: Unmapped MMIO read fault -> syscall 58 ctx.pc check -> cross-thread .text ACT_PATCH
 *       (lwz -> b cold_read_stub) + dcbst/sync/icbi/sync/isync + syscall 57 recover + 1000x 0-fault loop
 *   T4: Unmapped MMIO write fault -> cross-thread .text ACT_PATCH (stw -> b cold_write_stub) + 1000x 0-fault loop
 *   T5: SYS_MEMORY_PROT_READ_ONLY write fault -> CAUSE_READ_ONLY -> ACT_MAP flip to READ_WRITE + recover
 *   T6: Full cleanup & sys_memory_get_user_memory_size leak check
 *
 * Log output: /dev_hdd0/tmp/cv1k_fmprobe.log + live TV screen via PSGL + cellDbgFont.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#include <sys/process.h>
#include <sys/spu_initialize.h>
#include <sys/memory.h>
#include <sys/ppu_thread.h>
#include <sys/event.h>
#include <sys/sys_time.h>
#include <sys/timer.h>
#include <cell/sysmodule.h>
#include <cell/pad.h>
#include <cell/dbgfont.h>
#include <sysutil/sysutil_common.h>
#include <sysutil/sysutil_sysparam.h>
#include <PSGL/psgl.h>
#include <PSGL/psglu.h>

SYS_PROCESS_PARAM(1001, 0x20000)

/* -------------------------------------------------------------------------- */
/* Logging (file + on-screen lines)                                           */
/* -------------------------------------------------------------------------- */
#define MAX_SCREEN_LINES 36
#define MAX_LINE_LEN     112

static char     g_lines[MAX_SCREEN_LINES][MAX_LINE_LEN];
static uint32_t g_line_colors[MAX_SCREEN_LINES];
static int      g_line_count = 0;
static FILE    *g_logf = NULL;
static volatile int g_exit_requested = 0;

static const uint32_t COL_WHITE  = 0xffffffffu;
static const uint32_t COL_CYAN   = 0xffffff00u; /* ABGR */
static const uint32_t COL_GREEN  = 0xff40ff40u;
static const uint32_t COL_YELLOW = 0xff40ffffu;
static const uint32_t COL_RED    = 0xff4040ffu;

static void plog_color(uint32_t col, const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    printf("%s\n", buf);
    if (g_logf) {
        fprintf(g_logf, "%s\n", buf);
        fflush(g_logf);
    }
    if (g_line_count < MAX_SCREEN_LINES) {
        strncpy(g_lines[g_line_count], buf, MAX_LINE_LEN - 1);
        g_lines[g_line_count][MAX_LINE_LEN - 1] = '\0';
        g_line_colors[g_line_count] = col;
        ++g_line_count;
    }
}

#define plog(...) plog_color(COL_WHITE, __VA_ARGS__)

static void sysutil_cb(uint64_t status, uint64_t param, void *userdata) {
    (void)param;
    (void)userdata;
    if (status == CELL_SYSUTIL_REQUEST_EXITGAME) {
        g_exit_requested = 1;
    }
}

/* -------------------------------------------------------------------------- */
/* Timebase & I-cache sync helpers                                            */
/* -------------------------------------------------------------------------- */
static inline uint64_t read_tb(void) {
    uint64_t v;
    __asm__ __volatile__("mftb %0" : "=r"(v));
    return v;
}

static void icache_sync_word(void *addr) {
    __asm__ __volatile__(
        "dcbst 0,%0\n\t"
        "sync\n\t"
        "icbi 0,%0\n\t"
        "sync\n\t"
        "isync\n\t"
        :: "r"(addr) : "memory");
}

/* -------------------------------------------------------------------------- */
/* Raw PPC32 code stubs inside executable .text (128B aligned per stub)       */
/* -------------------------------------------------------------------------- */
static uint32_t g_probe_read_code[32] __attribute__((aligned(128), section(".text"), used)) = {
    0x80630000u, /* 0: lwz r3, 0(r3)         <-- fault site */
    0x4e800020u, /* 1: blr */
    0x60000000u, /* 2: nop */
    0x60000000u, /* 3: nop */
    0x3c60cafeu, /* 4: lis r3, 0xCAFE        <-- cold_read_stub (+16) */
    0x6063babeu, /* 5: ori r3, r3, 0xBABE */
    0x4e800020u, /* 6: blr */
};

static uint32_t g_probe_write_code[32] __attribute__((aligned(128), section(".text"), used)) = {
    0x90830000u, /* 0: stw r4, 0(r3)         <-- fault site */
    0x38600000u, /* 1: li r3, 0 */
    0x4e800020u, /* 2: blr */
    0x60000000u, /* 3: nop */
    0x90850000u, /* 4: stw r4, 0(r5)         <-- cold_write_stub (+16) */
    0x38600001u, /* 5: li r3, 1 */
    0x4e800020u, /* 6: blr */
};

static uint32_t g_probe_ro_write_code[32] __attribute__((aligned(128), section(".text"), used)) = {
    0x90830000u, /* 0: stw r4, 0(r3)         <-- RO fault site (retried in-place after RW flip) */
    0x38600000u, /* 1: li r3, 0 */
    0x4e800020u, /* 2: blr */
};

static inline uint32_t call_read_stub(uint32_t addr) {
    uint32_t ret;
    __asm__ __volatile__(
        "mtctr %1\n\t"
        "mr 3, %2\n\t"
        "bctrl\n\t"
        "mr %0, 3\n\t"
        : "=&r"(ret)
        : "r"(g_probe_read_code), "r"(addr)
        : "r3", "lr", "ctr", "memory");
    return ret;
}

static inline uint32_t call_write_stub(uint32_t addr, uint32_t val, volatile uint32_t *sink) {
    uint32_t ret;
    __asm__ __volatile__(
        "mtctr %1\n\t"
        "mr 3, %2\n\t"
        "mr 4, %3\n\t"
        "mr 5, %4\n\t"
        "bctrl\n\t"
        "mr %0, 3\n\t"
        : "=&r"(ret)
        : "r"(g_probe_write_code), "r"(addr), "r"(val), "r"(sink)
        : "r3", "r4", "r5", "lr", "ctr", "memory");
    return ret;
}

static inline uint32_t call_ro_write_stub(uint32_t addr, uint32_t val) {
    uint32_t ret;
    __asm__ __volatile__(
        "mtctr %1\n\t"
        "mr 3, %2\n\t"
        "mr 4, %3\n\t"
        "bctrl\n\t"
        "mr %0, 3\n\t"
        : "=&r"(ret)
        : "r"(g_probe_ro_write_code), "r"(addr), "r"(val)
        : "r3", "r4", "lr", "ctr", "memory");
    return ret;
}

/* -------------------------------------------------------------------------- */
/* Fault monitor shared state                                                 */
/* -------------------------------------------------------------------------- */
enum {
    MODE_IDLE = 0,
    MODE_PATCH_READ = 1,
    MODE_PATCH_WRITE = 2,
    MODE_UNPROTECT_RO = 3,
};

struct MonitorState {
    sys_event_queue_t queue;
    volatile int stop;
    volatile int mode;
    volatile uint32_t ro_map_addr;
    volatile uint32_t fault_count;
    volatile uint64_t last_source;
    volatile uint64_t last_addr;
    volatile uint32_t last_tid;
    volatile uint32_t last_cause;
    volatile uint32_t last_type;
    volatile int      last_ctx_rc;
    volatile uint64_t last_pc;
    volatile uint64_t last_gpr3;
    volatile uint64_t last_gpr4;
    volatile int      last_prot_rc;
    volatile int      last_rec_rc;
    volatile uint64_t last_handle_ticks;
};

static MonitorState g_mon;

static void monitor_thread_entry(uint64_t arg) {
    (void)arg;
    while (!g_mon.stop) {
        sys_event_t ev;
        int rc = sys_event_queue_receive(g_mon.queue, &ev, 50000); /* 50 ms poll */
        if (rc != 0) continue;

        uint64_t t0 = read_tb();
        uint64_t faddr = SYS_MEMORY_PAGE_FAULT_GET_ADDRESS(ev);
        uint32_t tid   = (uint32_t)SYS_MEMORY_PAGE_FAULT_GET_TARGET_ID(ev);
        uint32_t cause = (uint32_t)SYS_MEMORY_PAGE_FAULT_GET_CAUSE(ev);
        uint32_t type  = (uint32_t)SYS_MEMORY_PAGE_FAULT_GET_TYPE(ev);

        sys_ppu_thread_icontext_t ctx;
        memset(&ctx, 0, sizeof(ctx));
        int crc = sys_ppu_thread_get_page_fault_context(tid, &ctx);

        g_mon.last_source = ev.source;
        g_mon.last_addr   = faddr;
        g_mon.last_tid    = tid;
        g_mon.last_cause  = cause;
        g_mon.last_type   = type;
        g_mon.last_ctx_rc = crc;
        g_mon.last_pc     = ctx.pc;
        g_mon.last_gpr3   = ctx.gpr[3];
        g_mon.last_gpr4   = ctx.gpr[4];
        g_mon.last_prot_rc = 0;

        int mode = g_mon.mode;
        if (crc == 0 && mode == MODE_PATCH_READ &&
            ctx.pc == (uint64_t)(uintptr_t)&g_probe_read_code[0]) {
            /* ACT_PATCH: replace lwz with `b +16` (cold_read_stub) */
            g_probe_read_code[0] = 0x48000010u;
            icache_sync_word(&g_probe_read_code[0]);
        } else if (crc == 0 && mode == MODE_PATCH_WRITE &&
                   ctx.pc == (uint64_t)(uintptr_t)&g_probe_write_code[0]) {
            /* ACT_PATCH: replace stw with `b +16` (cold_write_stub) */
            g_probe_write_code[0] = 0x48000010u;
            icache_sync_word(&g_probe_write_code[0]);
        } else if (mode == MODE_UNPROTECT_RO) {
            /* ACT_MAP: restore READ_WRITE on the mapped region */
            int prc = sys_mmapper_change_address_access_right(
                (sys_addr_t)g_mon.ro_map_addr, SYS_MEMORY_PROT_READ_WRITE);
            g_mon.last_prot_rc = prc;
        }

        int rrc = sys_ppu_thread_recover_page_fault(tid);
        g_mon.last_rec_rc = rrc;
        g_mon.last_handle_ticks = read_tb() - t0;
        __asm__ __volatile__("lwsync" ::: "memory");
        g_mon.fault_count++;
    }
    sys_ppu_thread_exit(0);
}

/* -------------------------------------------------------------------------- */
/* Worker thread for safe fault execution (isolates any unexpected fault)     */
/* -------------------------------------------------------------------------- */
struct WorkerArg {
    int op; /* 3=T3 read, 4=T4 write, 5=T5 RO write */
    uint32_t addr;
    uint32_t val;
    volatile uint32_t sink;
    volatile uint32_t ret0;
    volatile uint32_t ret_loop;
    volatile uint64_t fault_ticks;
    volatile uint64_t loop_ticks;
    volatile int done;
};

static void worker_thread_entry(uint64_t raw_arg) {
    WorkerArg *wa = (WorkerArg *)(uintptr_t)raw_arg;
    if (wa->op == 3) {
        uint64_t t0 = read_tb();
        wa->ret0 = call_read_stub(wa->addr);
        uint64_t t1 = read_tb();
        wa->fault_ticks = t1 - t0;

        uint32_t acc = 0;
        uint64_t l0 = read_tb();
        for (int i = 0; i < 1000; ++i) {
            acc ^= call_read_stub(wa->addr);
        }
        uint64_t l1 = read_tb();
        wa->loop_ticks = l1 - l0;
        wa->ret_loop = (acc == 0u) ? wa->ret0 : 0xDEAD0000u; /* 1000 XORs of same val == 0 */
    } else if (wa->op == 4) {
        wa->sink = 0u;
        uint64_t t0 = read_tb();
        wa->ret0 = call_write_stub(wa->addr, wa->val, &wa->sink);
        uint64_t t1 = read_tb();
        wa->fault_ticks = t1 - t0;

        uint32_t ok_cnt = 0;
        uint64_t l0 = read_tb();
        for (int i = 0; i < 1000; ++i) {
            ok_cnt += call_write_stub(wa->addr, wa->val + (uint32_t)i, &wa->sink);
        }
        uint64_t l1 = read_tb();
        wa->loop_ticks = l1 - l0;
        wa->ret_loop = ok_cnt;
    } else if (wa->op == 5) {
        uint64_t t0 = read_tb();
        wa->ret0 = call_ro_write_stub(wa->addr, wa->val);
        uint64_t t1 = read_tb();
        wa->fault_ticks = t1 - t0;
    }
    __asm__ __volatile__("lwsync" ::: "memory");
    wa->done = 1;
    sys_ppu_thread_exit(0);
}

static bool run_worker_with_timeout(WorkerArg *wa, const char *name, uint64_t timeout_us) {
    wa->done = 0;
    sys_ppu_thread_t tid = 0;
    int rc = sys_ppu_thread_create(&tid, worker_thread_entry, (uint64_t)(uintptr_t)wa,
                                   1002, 0x10000, SYS_PPU_THREAD_CREATE_JOINABLE, name);
    if (rc != 0) {
        plog_color(COL_RED, "  %s: thread_create failed rc=0x%08X", name, (unsigned)rc);
        return false;
    }
    uint64_t t0 = sys_time_get_system_time();
    while (!wa->done) {
        if (sys_time_get_system_time() - t0 > timeout_us) {
            plog_color(COL_RED, "  %s: TIMEOUT (worker likely faulted unhandled!)", name);
            return false;
        }
        sys_timer_usleep(1000);
    }
    uint64_t exit_val = 0;
    sys_ppu_thread_join(tid, &exit_val);
    return true;
}

/* -------------------------------------------------------------------------- */
/* Run T1 - T6 probe suite                                                    */
/* -------------------------------------------------------------------------- */
static void run_all_probes(uint32_t host_mb, unsigned dev_w, unsigned dev_h) {
    const double tb_mhz = (double)sys_time_get_timebase_frequency() / 1e6;
    sys_memory_info_t mi_start, mi_after_map, mi_end;
    memset(&mi_start, 0, sizeof(mi_start));
    sys_memory_get_user_memory_size(&mi_start);

    plog_color(COL_CYAN, "=== CV1000 512MB Fastmem & Page-Fault Probe (Cell SDK 4.75 + PSGL) ===");
    plog("PSGL active: %ux%u hostMem=%uMB | TB=%.2f MHz | freeMem=%.2f / %.2f MB",
         dev_w, dev_h, host_mb, tb_mhz,
         (double)mi_start.available_user_memory / (1024.0 * 1024.0),
         (double)mi_start.total_user_memory / (1024.0 * 1024.0));
    plog("Stubs in .text: rd=0x%08X wr=0x%08X ro=0x%08X",
         (unsigned)(uintptr_t)g_probe_read_code,
         (unsigned)(uintptr_t)g_probe_write_code,
         (unsigned)(uintptr_t)g_probe_ro_write_code);

    /* Create local PPU event queue for page-fault notification */
    memset(&g_mon, 0, sizeof(g_mon));
    sys_event_queue_attribute_t qa;
    sys_event_queue_attribute_initialize(qa);
    qa.attr_protocol = SYS_SYNC_PRIORITY;
    qa.type = SYS_PPU_QUEUE;
    strncpy(qa.name, "fmprobe", sizeof(qa.name) - 1);
    int rc_q = sys_event_queue_create(&g_mon.queue, &qa, SYS_EVENT_QUEUE_LOCAL, 16);
    if (rc_q != 0) {
        plog_color(COL_RED, "FATAL: sys_event_queue_create rc=0x%08X", (unsigned)rc_q);
        return;
    }

    /* T1: Probe 3 window configurations (512MB, align 256MB) */
    plog_color(COL_CYAN, "[T1] Probing 512MB sys_mmapper windows + syscall 327:");
    struct WinCfg { const char *label; uint64_t flags; uint64_t gran; };
    const WinCfg cfgs[3] = {
        { "1M+SPU_ALLOW", SYS_MEMORY_PAGE_SIZE_1M  | SYS_MEMORY_ACCESS_RIGHT_PPU_THR | SYS_MEMORY_ACCESS_RIGHT_SPU_THR | SYS_MEMORY_PAGE_FAULT_NOTIFICATION_SPU_ALLOW, SYS_MEMORY_GRANULARITY_1M  },
        { "1M_PLAIN    ", SYS_MEMORY_PAGE_SIZE_1M  | SYS_MEMORY_ACCESS_RIGHT_PPU_THR | SYS_MEMORY_ACCESS_RIGHT_SPU_THR,                                               SYS_MEMORY_GRANULARITY_1M  },
        { "64K_PLAIN   ", SYS_MEMORY_PAGE_SIZE_64K | SYS_MEMORY_ACCESS_RIGHT_PPU_THR | SYS_MEMORY_ACCESS_RIGHT_SPU_THR,                                               SYS_MEMORY_GRANULARITY_64K },
    };

    sys_addr_t chosen_win = 0;
    uint64_t   chosen_gran = 0;
    const char *chosen_lbl = NULL;

    for (int i = 0; i < 3; ++i) {
        sys_addr_t win = 0;
        int ra = sys_mmapper_allocate_address(0x20000000u, cfgs[i].flags, 0x10000000u, &win);
        int rn = (ra == 0) ? sys_mmapper_enable_page_fault_notification(win, g_mon.queue) : -1;
        bool align512 = (ra == 0) && ((win & 0x1fffffffu) == 0u) && (win < 0x80000000u);
        plog_color((ra == 0 && rn == 0) ? COL_GREEN : COL_YELLOW,
                   "  %s: alloc=0x%08X win=0x%08X (<2G&512M=%d) notify327=0x%08X",
                   cfgs[i].label, (unsigned)ra, (unsigned)win, (int)align512, (unsigned)rn);
        if (ra == 0) {
            if (!chosen_win && rn == 0) {
                chosen_win = win;
                chosen_gran = cfgs[i].gran;
                chosen_lbl = cfgs[i].label;
            } else {
                sys_mmapper_free_address(win);
            }
        }
    }

    if (!chosen_win) {
        plog_color(COL_RED, "[T1] FAIL: No 512MB window accepted syscall 327.");
        sys_event_queue_destroy(g_mon.queue, 0);
        return;
    }
    plog_color(COL_GREEN, "[T1] PASS: Selected %s win=0x%08X", chosen_lbl, (unsigned)chosen_win);

    /* Start fault monitor thread (higher priority than worker) */
    sys_ppu_thread_t mon_tid = 0;
    int rc_mt = sys_ppu_thread_create(&mon_tid, monitor_thread_entry, 0,
                                      990, 0x10000, SYS_PPU_THREAD_CREATE_JOINABLE, "fm_mon");
    if (rc_mt != 0) {
        plog_color(COL_RED, "FATAL: monitor thread create rc=0x%08X", (unsigned)rc_mt);
        sys_mmapper_free_address(chosen_win);
        sys_event_queue_destroy(g_mon.queue, 0);
        return;
    }

    /* T2: Allocate 8MB physical RAM and dual-map at 0x0C000000 and 0x0C800000 */
    const size_t RAM_SZ = 8u * 1024u * 1024u;
    sys_memory_t ram_id = SYS_MEMORY_ID_INVALID;
    int rc_am = sys_mmapper_allocate_memory(RAM_SZ, chosen_gran, &ram_id);
    int rc_m0 = (rc_am == 0) ? sys_mmapper_map_memory(chosen_win + 0x0C000000u, ram_id, SYS_MEMORY_PROT_READ_WRITE) : -1;
    int rc_m1 = (rc_am == 0) ? sys_mmapper_map_memory(chosen_win + 0x0C800000u, ram_id, SYS_MEMORY_PROT_READ_WRITE) : -1;

    bool t2_ok = false;
    uint32_t mirror_val = 0;
    if (rc_am == 0 && rc_m0 == 0 && rc_m1 == 0) {
        volatile uint32_t *v0 = (volatile uint32_t *)(uintptr_t)(chosen_win + 0x0C000100u);
        volatile uint32_t *v1 = (volatile uint32_t *)(uintptr_t)(chosen_win + 0x0C800100u);
        *v0 = 0x12345678u;
        __asm__ __volatile__("sync" ::: "memory");
        mirror_val = *v1;
        t2_ok = (mirror_val == 0x12345678u);
    }
    sys_memory_get_user_memory_size(&mi_after_map);
    plog_color(t2_ok ? COL_GREEN : COL_RED,
               "[T2] %s: alloc8M=0x%X map0=0x%X map1=0x%X mirror=0x%08X freeNow=%.2fMB",
               t2_ok ? "PASS" : "FAIL", (unsigned)rc_am, (unsigned)rc_m0, (unsigned)rc_m1,
               (unsigned)mirror_val, (double)mi_after_map.available_user_memory / (1024.0 * 1024.0));

    /* T3: Unmapped MMIO read fault + cross-thread .text ACT_PATCH */
    {
        uint32_t f_before = g_mon.fault_count;
        g_mon.mode = MODE_PATCH_READ;
        __asm__ __volatile__("sync" ::: "memory");

        WorkerArg wa;
        memset(&wa, 0, sizeof(wa));
        wa.op   = 3;
        wa.addr = (uint32_t)(chosen_win + 0x18000000u); /* EPIC12 MMIO hole */
        bool ran = run_worker_with_timeout(&wa, "fm_t3", 2000000ULL);
        uint32_t f_delta = g_mon.fault_count - f_before;

        bool t3_ok = ran && (f_delta == 1u) && (wa.ret0 == 0xCAFEBABEu) &&
                     (wa.ret_loop == 0xCAFEBABEu) &&
                     (g_mon.last_cause == SYS_MEMORY_PAGE_FAULT_CAUSE_NON_MAPPED) &&
                     (g_mon.last_ctx_rc == 0) &&
                     (g_mon.last_pc == (uint64_t)(uintptr_t)&g_probe_read_code[0]);
        plog_color(t3_ok ? COL_GREEN : COL_RED,
                   "[T3] %s: RD patch faults=%u ret=0x%08X 1000x=%s cause=%u ctx=0x%X rec=0x%X",
                   t3_ok ? "PASS" : "FAIL", f_delta, wa.ret0,
                   (wa.ret_loop == 0xCAFEBABEu) ? "OK" : "BAD",
                   g_mon.last_cause, (unsigned)g_mon.last_ctx_rc, (unsigned)g_mon.last_rec_rc);
        plog("     T3 detail: pc=0x%08X(exp 0x%08X) fault_us=%.1f mon_us=%.1f 1000x_us=%.1f",
             (unsigned)g_mon.last_pc, (unsigned)(uintptr_t)&g_probe_read_code[0],
             (double)wa.fault_ticks / tb_mhz, (double)g_mon.last_handle_ticks / tb_mhz,
             (double)wa.loop_ticks / tb_mhz);
    }

    /* T4: Unmapped MMIO write fault + cross-thread .text ACT_PATCH */
    {
        uint32_t f_before = g_mon.fault_count;
        g_mon.mode = MODE_PATCH_WRITE;
        __asm__ __volatile__("sync" ::: "memory");

        WorkerArg wa;
        memset(&wa, 0, sizeof(wa));
        wa.op   = 4;
        wa.addr = (uint32_t)(chosen_win + 0x18000004u);
        wa.val  = 0x55AA1000u;
        bool ran = run_worker_with_timeout(&wa, "fm_t4", 2000000ULL);
        uint32_t f_delta = g_mon.fault_count - f_before;

        bool t4_ok = ran && (f_delta == 1u) && (wa.ret0 == 1u) && (wa.ret_loop == 1000u) &&
                     (wa.sink == 0x55AA1000u + 999u) &&
                     (g_mon.last_cause == SYS_MEMORY_PAGE_FAULT_CAUSE_NON_MAPPED) &&
                     (g_mon.last_pc == (uint64_t)(uintptr_t)&g_probe_write_code[0]);
        plog_color(t4_ok ? COL_GREEN : COL_RED,
                   "[T4] %s: WR patch faults=%u ret0=%u 1000x=%u sink=0x%08X fault_us=%.1f",
                   t4_ok ? "PASS" : "FAIL", f_delta, wa.ret0, wa.ret_loop,
                   (unsigned)wa.sink, (double)wa.fault_ticks / tb_mhz);
    }

    /* T5: RO write protection fault -> CAUSE_READ_ONLY -> ACT_MAP flip to RW + recover */
    if (t2_ok) {
        uint32_t map0_addr = (uint32_t)(chosen_win + 0x0C000000u);
        int rc_ro = sys_mmapper_change_address_access_right(map0_addr, SYS_MEMORY_PROT_READ_ONLY);
        if (rc_ro != 0) {
            plog_color(COL_YELLOW, "[T5] SKIP/FAIL: set READ_ONLY rc=0x%08X", (unsigned)rc_ro);
        } else {
            uint32_t f_before = g_mon.fault_count;
            g_mon.ro_map_addr = map0_addr;
            g_mon.mode = MODE_UNPROTECT_RO;
            __asm__ __volatile__("sync" ::: "memory");

            WorkerArg wa;
            memset(&wa, 0, sizeof(wa));
            wa.op   = 5;
            wa.addr = map0_addr + 0x200u;
            wa.val  = 0xA5A55A5Au;
            bool ran = run_worker_with_timeout(&wa, "fm_t5", 2000000ULL);
            uint32_t f_delta = g_mon.fault_count - f_before;

            volatile uint32_t *m0 = (volatile uint32_t *)(uintptr_t)(chosen_win + 0x0C000200u);
            volatile uint32_t *m1 = (volatile uint32_t *)(uintptr_t)(chosen_win + 0x0C800200u);
            uint32_t v0 = *m0, v1 = *m1;

            bool t5_ok = ran && (f_delta == 1u) &&
                         (g_mon.last_cause == SYS_MEMORY_PAGE_FAULT_CAUSE_READ_ONLY) &&
                         (g_mon.last_prot_rc == 0) &&
                         (v0 == 0xA5A55A5Au) && (v1 == 0xA5A55A5Au);
            plog_color(t5_ok ? COL_GREEN : COL_RED,
                       "[T5] %s: RO->RW faults=%u cause=%u prot=0x%X v0=0x%08X v1=0x%08X us=%.1f",
                       t5_ok ? "PASS" : "FAIL", f_delta, g_mon.last_cause,
                       (unsigned)g_mon.last_prot_rc, v0, v1, (double)wa.fault_ticks / tb_mhz);
        }
    }

    /* T6: Cleanup & memory leak check */
    g_mon.stop = 1;
    uint64_t mon_exit = 0;
    sys_ppu_thread_join(mon_tid, &mon_exit);

    sys_memory_t un_id0 = 0, un_id1 = 0;
    int rc_u0 = (rc_m0 == 0) ? sys_mmapper_unmap_memory(chosen_win + 0x0C000000u, &un_id0) : 0;
    int rc_u1 = (rc_m1 == 0) ? sys_mmapper_unmap_memory(chosen_win + 0x0C800000u, &un_id1) : 0;
    int rc_fm = (rc_am == 0) ? sys_mmapper_free_memory(ram_id) : 0;
    int rc_fa = sys_mmapper_free_address(chosen_win);
    int rc_dq = sys_event_queue_destroy(g_mon.queue, 0);

    memset(&mi_end, 0, sizeof(mi_end));
    sys_memory_get_user_memory_size(&mi_end);
    int64_t leak = (int64_t)mi_start.available_user_memory - (int64_t)mi_end.available_user_memory;
    bool t6_ok = (rc_u0 == 0 && rc_u1 == 0 && rc_fm == 0 && rc_fa == 0 && rc_dq == 0 && leak == 0);
    plog_color(t6_ok ? COL_GREEN : COL_YELLOW,
               "[T6] %s: unmap=%X/%X freeMem=%X freeAddr=%X dq=%X leak=%lld B",
               t6_ok ? "PASS" : "WARN", (unsigned)rc_u0, (unsigned)rc_u1,
               (unsigned)rc_fm, (unsigned)rc_fa, (unsigned)rc_dq, (long long)leak);

    plog_color(COL_CYAN, "Log saved: /dev_hdd0/tmp/cv1k_fmprobe.log");
    plog_color(COL_YELLOW, "Press X / O / START or PS->Quit to return to XMB (auto-exit in 45s)");
}

/* -------------------------------------------------------------------------- */
/* Minimal PSGL setup + result display loop                                   */
/* -------------------------------------------------------------------------- */
int main(void) {
    sys_spu_initialize(6, 0);

    cellSysmoduleLoadModule(CELL_SYSMODULE_GCM_SYS);
    cellSysmoduleLoadModule(CELL_SYSMODULE_FS);
    cellSysmoduleLoadModule(CELL_SYSMODULE_RESC);
    cellSysutilRegisterCallback(0, sysutil_cb, NULL);
    cellPadInit(1);

    g_logf = fopen("/dev_hdd0/tmp/cv1k_fmprobe.log", "w");
    plog("[BOOT] stage 1: sysmodules + log opened (%s)", g_logf ? "OK" : "NULL");

    /* Match RetroArch PSGL init (4 MB host memory) */
    const uint32_t host_mb = 4;
    PSGLinitOptions initOpts;
    memset(&initOpts, 0, sizeof(initOpts));
    initOpts.enable = PSGL_INIT_MAX_SPUS | PSGL_INIT_INITIALIZE_SPUS | PSGL_INIT_HOST_MEMORY_SIZE;
    initOpts.maxSPUs = 1;
    initOpts.initializeSPUs = GL_FALSE;
    initOpts.hostMemorySize = host_mb * 1024u * 1024u;
    plog("[BOOT] stage 2: psglInit...");
    psglInit(&initOpts);
    plog("[BOOT] stage 3: psglCreateDeviceAuto...");

    PSGLdevice *device = psglCreateDeviceAuto(GL_ARGB_SCE, GL_DEPTH_COMPONENT24, GL_MULTISAMPLING_NONE_SCE);
    plog("[BOOT] stage 4: device=%p", (void *)device);
    PSGLcontext *ctx = device ? psglCreateContext() : NULL;
    GLuint dev_w = 1280, dev_h = 720;
    if (device && ctx) {
        psglMakeCurrent(ctx, device);
        psglResetCurrentContext();
        psglGetDeviceDimensions(device, &dev_w, &dev_h);
        glViewport(0, 0, dev_w, dev_h);
        glClearColor(0.05f, 0.07f, 0.12f, 1.0f);

        CellDbgFontConfig fcfg;
        fcfg.bufSize = 4096;
        fcfg.screenWidth = dev_w;
        fcfg.screenHeight = dev_h;
        cellDbgFontInit(&fcfg);
    }

    run_all_probes(host_mb, dev_w, dev_h);

    if (g_logf) {
        fclose(g_logf);
        g_logf = NULL;
    }

    /* Display results on TV until button press, PS quit, or 45s timeout */
    uint64_t show_start = sys_time_get_system_time();
    while (!g_exit_requested) {
        cellSysutilCheckCallback();

        CellPadData pad;
        if (cellPadGetData(0, &pad) == 0 && pad.len > 0) {
            /* START (bit3 of button[2]) or CROSS/CIRCLE (bits 6/5 of button[3]) */
            if ((pad.button[2] & 0x0008u) || (pad.button[3] & 0x0060u)) {
                break;
            }
        }
        if (sys_time_get_system_time() - show_start > 45000000ULL) {
            break;
        }

        if (device && ctx) {
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            float y = 0.05f;
            for (int i = 0; i < g_line_count; ++i) {
                cellDbgFontPuts(0.04f, y, 0.72f, g_line_colors[i], g_lines[i]);
                y += 0.036f;
            }
            cellDbgFontDraw();
            psglSwap();
        } else {
            sys_timer_usleep(16000);
        }
    }

    if (device && ctx) {
        cellDbgFontExit();
        psglDestroyContext(ctx);
        psglDestroyDevice(device);
    }
    psglExit();
    cellPadEnd();
    cellSysutilUnregisterCallback(0);
    sys_process_exit(0);
    return 0;
}
