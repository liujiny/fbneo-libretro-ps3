/* PS3 512MB Sparse Fastmem + ACT_PATCH Page-Fault Engine for universal SH-3 DRC.
 * Verified on real PS3 hardware (192.168.2.185, Cell SDK 4.75 + PSGL):
 *   - Window flags MUST include SYS_MEMORY_PAGE_SIZE_1M | PPU_THR | SPU_THR | SPU_ALLOW
 *     (T1 PASS: win=0x50000000, syscall 327 notify=0; 1M_PLAIN / 64K_PLAIN return 0x80010002).
 *   - 8MB Type A/B RAM dual-mapped at win+0x0C000000 & win+0x0C800000 (T2 PASS, zero mirror mask).
 *   - Cross-thread .text ACT_PATCH via syscall 58 (ctx.pc) + dcbst/sync/icbi/sync/isync + syscall 57
 *     (T3/T4 PASS: ~22-28 us first-fault, 0 faults thereafter).
 *   - Clean unmap/free/destroy with 0 B memory leak (T6 PASS).
 *   - Note: Hardware RO page protection (T5) returned 0x80010002; SMC is handled via 256KB 64B write stamps.
 */
#ifndef FBNEO_SH3_DRC_FASTMEM_PS3_H
#define FBNEO_SH3_DRC_FASTMEM_PS3_H

#if defined(__PS3__) && defined(SH3_DRC_FASTMEM_PS3) && SH3_DRC_FASTMEM_PS3

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#if defined(__PSL1GHT__)
#include <ppu-types.h>
#include <ppu-lv2.h>
#include <sys/memory.h>
#include <lv2/memory.h>
#include <sys/thread.h>
#include <lv2/thread.h>
#include <sys/event_queue.h>
#include <sys/systime.h>

#ifndef SYS_MEMORY_PAGE_FAULT_NOTIFICATION_SPU_ALLOW
#define SYS_MEMORY_PAGE_FAULT_NOTIFICATION_SPU_ALLOW 0x0000000000010000ULL
#endif
#ifndef SYS_MEMORY_PAGE_FAULT_CAUSE_NON_MAPPED
#define SYS_MEMORY_PAGE_FAULT_CAUSE_NON_MAPPED 0x00000002U
#endif
#ifndef SYS_MEMORY_GRANULARITY_1M
#define SYS_MEMORY_GRANULARITY_1M SYS_MEMORY_PAGE_SIZE_1M
#endif
#define SH3_FM_MEM_ID_INVALID ((sys_mem_id_t)0xFFFFFFFFu)
#define SH3_FM_PF_GET_ADDRESS(ev)   ((ev).data_1)
#define SH3_FM_PF_GET_TARGET_ID(ev) ((ev).data_2 & 0xffffffffU)
#define SH3_FM_PF_GET_CAUSE(ev)     ((ev).data_3 & 0x3U)
#define SH3_FM_PF_GET_TYPE(ev)      ((ev).data_2 >> 32)

typedef sys_mem_addr_t sh3_fm_addr_t;
typedef sys_mem_id_t   sh3_fm_mem_t;
typedef struct {
    uint64_t gpr[32];
    uint32_t cr;
    uint32_t rsv1;
    uint64_t xer;
    uint64_t lr;
    uint64_t ctr;
    uint64_t pc;
} sh3_fm_icontext_t;

static inline s32 sh3_fm_enable_pf_notify(sh3_fm_addr_t start, sys_event_queue_t q) {
    lv2syscall2(327, (u64)start, (u64)q);
    return_to_user_prog(s32);
}
static inline s32 sh3_fm_get_pf_context(u32 tid, sh3_fm_icontext_t *ctx) {
    lv2syscall2(58, (u64)tid, (u64)(uintptr_t)ctx);
    return_to_user_prog(s32);
}
#else
#include <sys/memory.h>
#include <sys/ppu_thread.h>
#include <sys/event.h>
#include <sys/timer.h>
#define SH3_FM_MEM_ID_INVALID SYS_MEMORY_ID_INVALID
#define SH3_FM_PF_GET_ADDRESS(ev)   SYS_MEMORY_PAGE_FAULT_GET_ADDRESS(ev)
#define SH3_FM_PF_GET_TARGET_ID(ev) SYS_MEMORY_PAGE_FAULT_GET_TARGET_ID(ev)
#define SH3_FM_PF_GET_CAUSE(ev)     SYS_MEMORY_PAGE_FAULT_GET_CAUSE(ev)
#define SH3_FM_PF_GET_TYPE(ev)      SYS_MEMORY_PAGE_FAULT_GET_TYPE(ev)
typedef sys_addr_t                sh3_fm_addr_t;
typedef sys_memory_t              sh3_fm_mem_t;
typedef sys_ppu_thread_icontext_t sh3_fm_icontext_t;
#endif

#define SH3_FM_WINDOW_SIZE   0x20000000u /* 512 MiB sparse virtual window */
#define SH3_FM_WINDOW_ALIGN  0x10000000u /* 256 MiB LV2 segment alignment */
#define SH3_FM_SITE_CAP      131072u     /* Power-of-2 open-addressed site table (2 MiB, covers full 8 MiB arena) */
#define SH3_FM_SITE_MASK     (SH3_FM_SITE_CAP - 1u)
#define SH3_FM_SITE_MAX_LIVE ((SH3_FM_SITE_CAP * 3u) / 4u) /* Keep load <= 75% (98,304 live sites) */
#define SH3_FM_PROBE_STEPS   64u
#define SH3_FM_LEARN_CAP     4096u       /* Power-of-2 fault-once guest PC set (16 KiB) */
#define SH3_FM_LEARN_MASK    (SH3_FM_LEARN_CAP - 1u)

struct Sh3FastmemSite {
    uint32_t fault_pc; /* .text address of lwz/lha/lbz/stw/sth/stb instruction (0 = empty) */
    uint32_t cold_pc;  /* .text address of corresponding BlockExit slow path */
    uint32_t guest_pc; /* SH-3 PC of the faulting memory instruction (for pf_learn) */
    uint8_t  sector;   /* Arena sector owning this site */
    uint8_t  patched;  /* 1 = already patched to `b cold_pc` */
    uint16_t pad;
};

struct Sh3FastmemState {
    int ready;
    volatile int stop;

    sh3_fm_addr_t     win;
    sys_event_queue_t queue;
    sys_ppu_thread_t  mon_tid;
    int               queue_ok;
    int               mon_ok;

    sh3_fm_mem_t      ram_id;
    sh3_fm_mem_t      rom_id;
    uint32_t          ram_bytes;
    uint32_t          rom_bytes;
    int               ram_mapped_0;
    int               ram_mapped_1;
    int               rom_mapped;

    uint8_t          *ram_ptr;
    uint8_t          *rom_ptr;

    volatile uint32_t faults;
    volatile uint32_t patches;
    volatile uint32_t misses;
    volatile uint32_t learned_count;
    uint32_t          live_sites;

    Sh3FastmemSite    sites[SH3_FM_SITE_CAP];
    uint32_t          learned_pcs[SH3_FM_LEARN_CAP];
};

static Sh3FastmemState g_sh3_fm;

static inline uint32_t sh3_fm_hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    return x;
}

static inline void sh3_fm_icache_sync_word(void *addr) {
    __asm__ __volatile__(
        "dcbst 0,%0\n\t"
        "sync\n\t"
        "icbi 0,%0\n\t"
        "sync\n\t"
        "isync\n\t"
        :: "r"(addr) : "memory");
}

static inline void sh3_fm_learn(uint32_t guest_pc) {
    if (!guest_pc) return;
    uint32_t h = sh3_fm_hash32(guest_pc) & SH3_FM_LEARN_MASK;
    for (uint32_t step = 0; step < 32u; ++step) {
        uint32_t idx = (h + step) & SH3_FM_LEARN_MASK;
        uint32_t cur = g_sh3_fm.learned_pcs[idx];
        if (cur == guest_pc) return;
        if (cur == 0u) {
            g_sh3_fm.learned_pcs[idx] = guest_pc;
            g_sh3_fm.learned_count++;
            return;
        }
    }
    /* Overwrite home slot if bucket full (conservative: causes checked emit) */
    g_sh3_fm.learned_pcs[h] = guest_pc;
}

static inline int sh3_fastmem_is_learned(uint32_t guest_pc) {
    if (!g_sh3_fm.ready || !guest_pc) return 0;
    uint32_t h = sh3_fm_hash32(guest_pc) & SH3_FM_LEARN_MASK;
    for (uint32_t step = 0; step < 32u; ++step) {
        uint32_t cur = g_sh3_fm.learned_pcs[(h + step) & SH3_FM_LEARN_MASK];
        if (cur == guest_pc) return 1;
        if (cur == 0u) return 0;
    }
    return 0;
}

static inline int sh3_fastmem_has_room(void) {
    return g_sh3_fm.ready && (g_sh3_fm.live_sites < SH3_FM_SITE_MAX_LIVE);
}

static inline int sh3_fastmem_register_site(uint32_t fault_pc, uint32_t cold_pc,
                                            uint32_t guest_pc, uint8_t sector) {
    if (!g_sh3_fm.ready || !fault_pc || !cold_pc) return 0;
    uint32_t h = sh3_fm_hash32(fault_pc) & SH3_FM_SITE_MASK;
    for (uint32_t step = 0; step < SH3_FM_PROBE_STEPS; ++step) {
        uint32_t idx = (h + step) & SH3_FM_SITE_MASK;
        Sh3FastmemSite &s = g_sh3_fm.sites[idx];
        if (s.fault_pc == 0u || s.fault_pc == fault_pc) {
            int is_new = (s.fault_pc == 0u);
            s.cold_pc  = cold_pc;
            s.guest_pc = guest_pc;
            s.sector   = sector;
            s.patched  = 0u;
            __asm__ __volatile__("lwsync" ::: "memory");
            s.fault_pc = fault_pc;
            if (is_new) g_sh3_fm.live_sites++;
            return 1;
        }
    }
    return 0;
}

static inline void sh3_fastmem_invalidate_sector(uint8_t sector) {
    if (!g_sh3_fm.ready) return;
    for (uint32_t i = 0; i < SH3_FM_SITE_CAP; ++i) {
        if (g_sh3_fm.sites[i].fault_pc != 0u && g_sh3_fm.sites[i].sector == sector) {
            g_sh3_fm.sites[i].fault_pc = 0u;
            g_sh3_fm.sites[i].patched  = 0u;
            if (g_sh3_fm.live_sites > 0u) g_sh3_fm.live_sites--;
        }
    }
}

static inline void sh3_fastmem_clear_sites(void) {
    if (!g_sh3_fm.ready) return;
    memset(g_sh3_fm.sites, 0, sizeof(g_sh3_fm.sites));
    g_sh3_fm.live_sites = 0u;
}

static inline Sh3FastmemSite *sh3_fm_find_site(uint32_t fault_pc) {
    uint32_t h = sh3_fm_hash32(fault_pc) & SH3_FM_SITE_MASK;
    for (uint32_t step = 0; step < SH3_FM_PROBE_STEPS; ++step) {
        Sh3FastmemSite &s = g_sh3_fm.sites[(h + step) & SH3_FM_SITE_MASK];
        if (s.fault_pc == fault_pc) return &s;
    }
    return NULL;
}

static void sh3_fm_log(const char *msg, int trunc) {
    int fd = open("/dev_hdd0/tmp/cv1k_fm_fault.log",
                  O_WRONLY | O_CREAT | (trunc ? O_TRUNC : O_APPEND), 0666);
    if (fd < 0) return;
    size_t len = strlen(msg);
    if (len > 0) { if (write(fd, msg, len) < 0) {} }
    close(fd);
}

#if defined(__PSL1GHT__)
static void sh3_fm_monitor_entry(void *arg) {
#else
static void sh3_fm_monitor_entry(uint64_t arg) {
#endif
    (void)arg;
    while (!g_sh3_fm.stop) {
        sys_event_t ev;
#if defined(__PSL1GHT__)
        int rc = sysEventQueueReceive(g_sh3_fm.queue, &ev, 50000); /* 50 ms poll */
#else
        int rc = sys_event_queue_receive(g_sh3_fm.queue, &ev, 50000); /* 50 ms poll */
#endif
        if (rc != 0) continue;

        uint64_t faddr = SH3_FM_PF_GET_ADDRESS(ev);
        uint32_t tid   = (uint32_t)SH3_FM_PF_GET_TARGET_ID(ev);
        uint32_t cause = (uint32_t)SH3_FM_PF_GET_CAUSE(ev);
        uint32_t type  = (uint32_t)SH3_FM_PF_GET_TYPE(ev);
        g_sh3_fm.faults++;

        sh3_fm_icontext_t ctx;
        memset(&ctx, 0, sizeof(ctx));
#if defined(__PSL1GHT__)
        int crc = sh3_fm_get_pf_context(tid, &ctx);
#else
        int crc = sys_ppu_thread_get_page_fault_context(tid, &ctx);
#endif

        if (crc == 0 && cause == SYS_MEMORY_PAGE_FAULT_CAUSE_NON_MAPPED) {
            uint32_t pc = (uint32_t)ctx.pc;
            Sh3FastmemSite *s = sh3_fm_find_site(pc);
            if (s && s->cold_pc) {
                int32_t rel = (int32_t)(s->cold_pc - pc);
                uint32_t *insn = (uint32_t *)(uintptr_t)pc;
                *insn = 0x48000000u | ((uint32_t)rel & 0x03fffffcu);
                sh3_fm_icache_sync_word(insn);
                s->patched = 1u;
                sh3_fm_learn(s->guest_pc);
                g_sh3_fm.patches++;
#if defined(__PSL1GHT__)
                sysThreadRecoverPageFault(tid);
#else
                sys_ppu_thread_recover_page_fault(tid);
#endif
                continue;
            }
        }
        /* Unrecognized fault: log full details immediately! */
        g_sh3_fm.misses++;
        {
            char buf[256];
            snprintf(buf, sizeof(buf),
                     "MISS #%u tid=0x%08X type=%u cause=%u faddr=0x%08X crc=0x%08X pc=0x%08X lr=0x%08X r4=0x%08X r11=0x%08X r12=0x%08X live=%u\n",
                     g_sh3_fm.misses, tid, type, cause, (uint32_t)faddr, (unsigned)crc,
                     (uint32_t)ctx.pc, (uint32_t)ctx.lr,
                     (uint32_t)ctx.gpr[4], (uint32_t)ctx.gpr[11], (uint32_t)ctx.gpr[12],
                     g_sh3_fm.live_sites);
            sh3_fm_log(buf, 0);
        }
    }
#if defined(__PSL1GHT__)
    sysThreadExit(0);
#else
    sys_ppu_thread_exit(0);
#endif
}

static void sh3_fastmem_shutdown(void) {
    g_sh3_fm.ready = 0;
    if (g_sh3_fm.mon_ok) {
        g_sh3_fm.stop = 1;
        uint64_t exit_val = 0;
#if defined(__PSL1GHT__)
        sysThreadJoin(g_sh3_fm.mon_tid, (u64 *)&exit_val);
#else
        sys_ppu_thread_join(g_sh3_fm.mon_tid, &exit_val);
#endif
        g_sh3_fm.mon_ok = 0;
    }
    sh3_fm_mem_t dummy = 0;
    if (g_sh3_fm.ram_mapped_0) {
#if defined(__PSL1GHT__)
        sysMMapperUnmapMemory(g_sh3_fm.win + 0x0C000000u, &dummy);
#else
        sys_mmapper_unmap_memory(g_sh3_fm.win + 0x0C000000u, &dummy);
#endif
        g_sh3_fm.ram_mapped_0 = 0;
    }
    if (g_sh3_fm.ram_mapped_1) {
#if defined(__PSL1GHT__)
        sysMMapperUnmapMemory(g_sh3_fm.win + 0x0C800000u, &dummy);
#else
        sys_mmapper_unmap_memory(g_sh3_fm.win + 0x0C800000u, &dummy);
#endif
        g_sh3_fm.ram_mapped_1 = 0;
    }
    if (g_sh3_fm.rom_mapped) {
#if defined(__PSL1GHT__)
        sysMMapperUnmapMemory(g_sh3_fm.win + 0x00000000u, &dummy);
#else
        sys_mmapper_unmap_memory(g_sh3_fm.win + 0x00000000u, &dummy);
#endif
        g_sh3_fm.rom_mapped = 0;
    }
    if (g_sh3_fm.ram_id != SH3_FM_MEM_ID_INVALID && g_sh3_fm.ram_id != 0) {
#if defined(__PSL1GHT__)
        sysMMapperFreeMemory(g_sh3_fm.ram_id);
#else
        sys_mmapper_free_memory(g_sh3_fm.ram_id);
#endif
        g_sh3_fm.ram_id = SH3_FM_MEM_ID_INVALID;
    }
    if (g_sh3_fm.rom_id != SH3_FM_MEM_ID_INVALID && g_sh3_fm.rom_id != 0) {
#if defined(__PSL1GHT__)
        sysMMapperFreeMemory(g_sh3_fm.rom_id);
#else
        sys_mmapper_free_memory(g_sh3_fm.rom_id);
#endif
        g_sh3_fm.rom_id = SH3_FM_MEM_ID_INVALID;
    }
    if (g_sh3_fm.win) {
#if defined(__PSL1GHT__)
        sysMMapperFreeAddress(g_sh3_fm.win);
#else
        sys_mmapper_free_address(g_sh3_fm.win);
#endif
        g_sh3_fm.win = 0;
    }
    if (g_sh3_fm.queue_ok) {
#if defined(__PSL1GHT__)
        sysEventQueueDestroy(g_sh3_fm.queue, 0);
#else
        sys_event_queue_destroy(g_sh3_fm.queue, 0);
#endif
        g_sh3_fm.queue_ok = 0;
    }
    g_sh3_fm.ram_ptr = NULL;
    g_sh3_fm.rom_ptr = NULL;
}

/* Allocate 512MB sparse window + physical RAM (8 or 16 MiB) + physical ROM (4 MiB).
 * Returns 1 on success (ram_out/rom_out point directly inside the 512MB window), 0 on fallback. */
static int sh3_fastmem_init(uint32_t ram_bytes, uint32_t rom_bytes,
                            uint8_t **ram_out, uint8_t **rom_out) {
    sh3_fastmem_shutdown();
    memset(&g_sh3_fm, 0, sizeof(g_sh3_fm));
    g_sh3_fm.ram_id = SH3_FM_MEM_ID_INVALID;
    g_sh3_fm.rom_id = SH3_FM_MEM_ID_INVALID;

    if ((ram_bytes != 0x00800000u && ram_bytes != 0x01000000u) || rom_bytes != 0x00400000u)
        return 0;

#if defined(__PSL1GHT__)
    sys_event_queue_attr_t qa;
    memset(&qa, 0, sizeof(qa));
    qa.attr_protocol = SYS_EVENT_QUEUE_PRIO;
    qa.type = SYS_EVENT_QUEUE_PPU;
    strncpy(qa.name, "sh3fm", sizeof(qa.name) - 1);
    if (sysEventQueueCreate(&g_sh3_fm.queue, &qa, SYS_EVENT_QUEUE_KEY_LOCAL, 16) != 0) {
#else
    sys_event_queue_attribute_t qa;
    sys_event_queue_attribute_initialize(qa);
    qa.attr_protocol = SYS_SYNC_PRIORITY;
    qa.type = SYS_PPU_QUEUE;
    strncpy(qa.name, "sh3fm", sizeof(qa.name) - 1);
    if (sys_event_queue_create(&g_sh3_fm.queue, &qa, SYS_EVENT_QUEUE_LOCAL, 16) != 0) {
#endif
        sh3_fastmem_shutdown();
        return 0;
    }
    g_sh3_fm.queue_ok = 1;

    /* Exact flag combination proven by T1 on 192.168.2.185 (0x1040A) */
    const uint64_t win_flags = SYS_MEMORY_PAGE_SIZE_1M
                             | SYS_MEMORY_ACCESS_RIGHT_PPU_THR
                             | SYS_MEMORY_ACCESS_RIGHT_SPU_THR
                             | SYS_MEMORY_PAGE_FAULT_NOTIFICATION_SPU_ALLOW;
#if defined(__PSL1GHT__)
    if (sysMMapperAllocateAddress(SH3_FM_WINDOW_SIZE, win_flags,
                                  SH3_FM_WINDOW_ALIGN, &g_sh3_fm.win) != 0) {
#else
    if (sys_mmapper_allocate_address(SH3_FM_WINDOW_SIZE, win_flags,
                                     SH3_FM_WINDOW_ALIGN, &g_sh3_fm.win) != 0) {
#endif
        sh3_fastmem_shutdown();
        return 0;
    }
#if defined(__PSL1GHT__)
    if (sh3_fm_enable_pf_notify(g_sh3_fm.win, g_sh3_fm.queue) != 0) {
#else
    if (sys_mmapper_enable_page_fault_notification(g_sh3_fm.win, g_sh3_fm.queue) != 0) {
#endif
        sh3_fastmem_shutdown();
        return 0;
    }

#if defined(__PSL1GHT__)
    if (sysMMapperAllocateMemory(ram_bytes, SYS_MEMORY_GRANULARITY_1M, &g_sh3_fm.ram_id) != 0 ||
        sysMMapperAllocateMemory(rom_bytes, SYS_MEMORY_GRANULARITY_1M, &g_sh3_fm.rom_id) != 0) {
#else
    if (sys_mmapper_allocate_memory(ram_bytes, SYS_MEMORY_GRANULARITY_1M, &g_sh3_fm.ram_id) != 0 ||
        sys_mmapper_allocate_memory(rom_bytes, SYS_MEMORY_GRANULARITY_1M, &g_sh3_fm.rom_id) != 0) {
#endif
        sh3_fastmem_shutdown();
        return 0;
    }

#if defined(__PSL1GHT__)
    if (sysMMapperMapMemory(g_sh3_fm.win + 0x0C000000u, g_sh3_fm.ram_id, SYS_MEMORY_PROT_READ_WRITE) != 0) {
#else
    if (sys_mmapper_map_memory(g_sh3_fm.win + 0x0C000000u, g_sh3_fm.ram_id, SYS_MEMORY_PROT_READ_WRITE) != 0) {
#endif
        sh3_fastmem_shutdown();
        return 0;
    }
    g_sh3_fm.ram_mapped_0 = 1;

    if (ram_bytes == 0x00800000u) {
#if defined(__PSL1GHT__)
        if (sysMMapperMapMemory(g_sh3_fm.win + 0x0C800000u, g_sh3_fm.ram_id, SYS_MEMORY_PROT_READ_WRITE) != 0) {
#else
        if (sys_mmapper_map_memory(g_sh3_fm.win + 0x0C800000u, g_sh3_fm.ram_id, SYS_MEMORY_PROT_READ_WRITE) != 0) {
#endif
            sh3_fastmem_shutdown();
            return 0;
        }
        g_sh3_fm.ram_mapped_1 = 1;
    }

#if defined(__PSL1GHT__)
    if (sysMMapperMapMemory(g_sh3_fm.win + 0x00000000u, g_sh3_fm.rom_id, SYS_MEMORY_PROT_READ_WRITE) != 0) {
#else
    if (sys_mmapper_map_memory(g_sh3_fm.win + 0x00000000u, g_sh3_fm.rom_id, SYS_MEMORY_PROT_READ_WRITE) != 0) {
#endif
        sh3_fastmem_shutdown();
        return 0;
    }
    g_sh3_fm.rom_mapped = 1;

#if defined(__PSL1GHT__)
    if (sysThreadCreate(&g_sh3_fm.mon_tid, sh3_fm_monitor_entry, NULL,
                        990, 0x10000, THREAD_JOINABLE, (char *)"sh3_fm_mon") != 0) {
#else
    if (sys_ppu_thread_create(&g_sh3_fm.mon_tid, sh3_fm_monitor_entry, 0,
                              990, 0x10000, SYS_PPU_THREAD_CREATE_JOINABLE, "sh3_fm_mon") != 0) {
#endif
        sh3_fastmem_shutdown();
        return 0;
    }
    g_sh3_fm.mon_ok = 1;

    g_sh3_fm.ram_bytes = ram_bytes;
    g_sh3_fm.rom_bytes = rom_bytes;
    g_sh3_fm.ram_ptr   = (uint8_t *)(uintptr_t)(g_sh3_fm.win + 0x0C000000u);
    g_sh3_fm.rom_ptr   = (uint8_t *)(uintptr_t)(g_sh3_fm.win + 0x00000000u);
    g_sh3_fm.ready     = 1;
    {
        char buf[160];
        snprintf(buf, sizeof(buf), "FM_INIT win=0x%08X ram=0x%08X(%uMB) rom=0x%08X\n",
                 (uint32_t)g_sh3_fm.win, (uint32_t)(uintptr_t)g_sh3_fm.ram_ptr,
                 ram_bytes >> 20, (uint32_t)(uintptr_t)g_sh3_fm.rom_ptr);
        sh3_fm_log(buf, 1);
    }

    if (ram_out) *ram_out = g_sh3_fm.ram_ptr;
    if (rom_out) *rom_out = g_sh3_fm.rom_ptr;
    return 1;
}

extern "C" void sh3_drc_fastmem_get_stats(uint32_t *win_base, uint32_t *faults,
                                          uint32_t *patches, uint32_t *learned) {
    if (win_base) *win_base = (uint32_t)g_sh3_fm.win;
    if (faults)   *faults   = g_sh3_fm.faults;
    if (patches)  *patches  = g_sh3_fm.patches;
    if (learned)  *learned  = g_sh3_fm.learned_count;
}

#endif /* __PS3__ && SH3_DRC_FASTMEM_PS3 */

#endif /* FBNEO_SH3_DRC_FASTMEM_PS3_H */
