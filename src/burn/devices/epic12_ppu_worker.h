#ifndef FBNEO_EPIC12_PPU_WORKER_H
#define FBNEO_EPIC12_PPU_WORKER_H
#if defined(__PSL1GHT__)
#include <sys/thread.h>
#include <lv2/thread.h>
#include <sys/sem.h>
#include <string.h>
typedef sys_sem_t epic12_sem_t;
#else
#include <sys/ppu_thread.h>
#include <sys/synchronization.h>
typedef sys_semaphore_t epic12_sem_t;
#endif
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
#include "ps3_benchmark.h"
#endif
/* Single producer, one immutable job in flight. Semaphores own publication
 * and completion; pending/enabled are accessed only by the main thread. */
struct Epic12PpuWorker {
    epic12_sem_t work, done;
    sys_ppu_thread_t thread;
    void (*callback)();
    bool ready, pending, enabled;
    volatile int stopping;
    unsigned submitted, synchronous;
    static void fence() { __asm__ volatile("sync" ::: "memory"); }
#if defined(__PSL1GHT__)
    static void entry(void *arg) {
        Epic12PpuWorker *self = (Epic12PpuWorker *)arg;
        for (;;) {
            if (sysSemWait(self->work,0)) continue;
            fence();
            if (self->stopping) break;
            self->callback();
            fence();
            sysSemPost(self->done,1);
        }
        sysThreadExit(0);
    }
    void init(void (*cb)()) {
        callback=cb; ready=pending=enabled=false; stopping=0;
        submitted=synchronous=0;
        sys_sem_attr_t attr;
        memset(&attr, 0, sizeof(attr));
        attr.attr_protocol = SYS_SEM_ATTR_PROTOCOL;
        attr.attr_pshared  = SYS_SEM_ATTR_PSHARED;
        if (sysSemCreate(&work,&attr,0,1)) return;
        if (sysSemCreate(&done,&attr,0,1)) {
            sysSemDestroy(work); return;
        }
        sys_ppu_thread_t current;
        s32 priority=1001;
        if (!sysThreadGetId(&current)) sysThreadGetPriority(current,&priority);
#ifdef EPIC12_PPU_WORKER_PRIORITY_DELTA
        priority += EPIC12_PPU_WORKER_PRIORITY_DELTA;
#endif
        fence();
        if (sysThreadCreate(&thread,entry,(void *)this,
                priority,128*1024,THREAD_JOINABLE,(char *)"epic12_worker")) {
            sysSemDestroy(done); sysSemDestroy(work); return;
        }
        ready=true;
    }
    void notify_wait() {
        if (!pending) return;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        const bool in_cpu = g_ps3_bench.phase_active[0] != 0;
        ps3_bench_phase_begin(6);
        if (in_cpu) ps3_bench_phase_begin(7);
#endif
        while (sysSemWait(done,0)) {}
        fence(); pending=false;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        if (in_cpu) ps3_bench_phase_end(7);
        ps3_bench_phase_end(6);
#endif
    }
    void notify(bool immutable) {
        if (ready && enabled && immutable) {
            fence();
            if (!sysSemPost(work,1)) { pending=true; ++submitted; return; }
        }
        ++synchronous; callback();
    }
    void set_threading(int value) { notify_wait(); enabled=value!=0; }
    void reset() { notify_wait(); }
    void scan() {} /* Match the existing PS3 zero-thread snapshot layout. */
    void exit() {
        if (!ready) return;
        notify_wait(); stopping=1; fence(); sysSemPost(work,1);
        u64 result=0; sysThreadJoin(thread,&result);
        sysSemDestroy(done); sysSemDestroy(work); ready=false;
    }
#else
    static void entry(uint64_t arg) {
        Epic12PpuWorker *self = (Epic12PpuWorker *)(uintptr_t)arg;
        for (;;) {
            if (sys_semaphore_wait(self->work,0)) continue;
            fence();
            if (self->stopping) break;
            self->callback();
            fence();
            sys_semaphore_post(self->done,1);
        }
        sys_ppu_thread_exit(0);
    }
    void init(void (*cb)()) {
        callback=cb; ready=pending=enabled=false; stopping=0;
        submitted=synchronous=0;
        sys_semaphore_attribute_t attr;
        sys_semaphore_attribute_initialize(attr);
        if (sys_semaphore_create(&work,&attr,0,1)) return;
        if (sys_semaphore_create(&done,&attr,0,1)) {
            sys_semaphore_destroy(work); return;
        }
        sys_ppu_thread_t current;
        int priority=1001;
        if (!sys_ppu_thread_get_id(&current)) sys_ppu_thread_get_priority(current,&priority);
#ifdef EPIC12_PPU_WORKER_PRIORITY_DELTA
        priority += EPIC12_PPU_WORKER_PRIORITY_DELTA;
#endif
        fence();
        if (sys_ppu_thread_create(&thread,entry,(uint64_t)(uintptr_t)this,
                priority,128*1024,SYS_PPU_THREAD_CREATE_JOINABLE,"epic12_worker")) {
            sys_semaphore_destroy(done); sys_semaphore_destroy(work); return;
        }
        ready=true;
    }
    void notify_wait() {
        if (!pending) return;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        /* Main-thread wall spans only. Phase 7 is the subset of phase 6
         * nested in CPU phase 0, so it must not be added a second time. */
        const bool in_cpu = g_ps3_bench.phase_active[0] != 0;
        ps3_bench_phase_begin(6);
        if (in_cpu) ps3_bench_phase_begin(7);
#endif
        while (sys_semaphore_wait(done,0)) {}
        fence(); pending=false;
#if defined(PS3_BENCH_FRAME_CENSUS) && PS3_BENCH_FRAME_CENSUS
        if (in_cpu) ps3_bench_phase_end(7);
        ps3_bench_phase_end(6);
#endif
    }
    void notify(bool immutable) {
        if (ready && enabled && immutable) {
            fence();
            if (!sys_semaphore_post(work,1)) { pending=true; ++submitted; return; }
        }
        ++synchronous; callback();
    }
    void set_threading(int value) { notify_wait(); enabled=value!=0; }
    void reset() { notify_wait(); }
    void scan() {} /* Match the existing PS3 zero-thread snapshot layout. */
    void exit() {
        if (!ready) return;
        notify_wait(); stopping=1; fence(); sys_semaphore_post(work,1);
        uint64_t result=0; sys_ppu_thread_join(thread,&result);
        sys_semaphore_destroy(done); sys_semaphore_destroy(work); ready=false;
    }
#endif
};
static Epic12PpuWorker thready;
#endif
