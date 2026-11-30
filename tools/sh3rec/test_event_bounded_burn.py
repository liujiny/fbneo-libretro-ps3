#!/usr/bin/env python3
"""Unit tests for Sh3EventBoundedBlitterBurn event-bounded fast-forward."""
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
source = (ROOT / 'src/cpu/sh4/sh4.cpp').read_text()
timer = source[source.index('struct sh4_dtimer\n'):source.index('static sh4_dtimer m_timer[3];')]

code = r'''
#include "sh3_static_deadline.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>

typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef int32_t INT32;

#define SCAN_VAR(x) ((void)0)
#define ratio_multi 100000

static int m_ratio = 100000;
static int m_test_irq = 0;
static int m_cpu_off = 0;
static bool sh3_static_enabled = true;

struct Sh3VM {
    int cycles;
};
static Sh3VM g_vm;
static INT32 m_sh4_icount = 0;
static INT32 sh3_total_cycles = 0;

static int blit_callback_fired = 0;
static int tmu_callback_fired = 0;

static void blit_cb(int) { ++blit_callback_fired; }
static void tmu_cb(int) { ++tmu_callback_fired; m_test_irq = 1; }

''' + timer + r'''

static sh4_dtimer m_timer[3];
static sh4_dtimer m_dma_timer[4];
static sh4_dtimer cave_blitter_delay;

static void sh4_run_timers(INT32 cycles) {
    m_timer[0].run_prescale(cycles);
    m_timer[1].run_prescale(cycles);
    m_timer[2].run_prescale(cycles);
    m_dma_timer[0].run(cycles);
    m_dma_timer[1].run(cycles);
    m_dma_timer[2].run(cycles);
    m_dma_timer[3].run(cycles);
    cave_blitter_delay.run(cycles);
}

INT32 Sh3EventBoundedBlitterBurn(INT32 max_cycles)
{
    if (!cave_blitter_delay.running) return 0;
    if (cave_blitter_delay.time_current >= cave_blitter_delay.time_trig) return 0;

    int blit_rem = (int)(cave_blitter_delay.time_trig - cave_blitter_delay.time_current);
    if (blit_rem <= 0) return 0;

    int limit = blit_rem;
    if (max_cycles > 0 && limit > max_cycles) limit = max_cycles;

    // TMU timers
    for (int i = 0; i < 3 && limit > 0; ++i) {
        if (m_timer[i].running) {
            limit = sh3_static_timer_allowance(limit, m_timer[i].running,
                m_timer[i].time_current, m_timer[i].time_trig,
                m_timer[i].prescale_counter, m_timer[i].timer_prescaler, m_ratio);
        }
    }

    // DMA timers
    for (int i = 0; i < 4 && limit > 0; ++i) {
        if (m_dma_timer[i].running) {
            limit = sh3_static_direct_timer_allowance(limit, m_dma_timer[i].running,
                m_dma_timer[i].time_current, m_dma_timer[i].time_trig);
        }
    }

    // Slice budget
    int budget = (sh3_static_enabled && g_vm.cycles > 0) ? g_vm.cycles : m_sh4_icount;
    if (budget > 0 && limit > budget) limit = budget;

    if (limit <= 0) limit = 1;

    m_sh4_icount -= limit;
    if (sh3_static_enabled && g_vm.cycles > 0) {
        g_vm.cycles -= limit;
        if (g_vm.cycles < 0) g_vm.cycles = 0;
    }
    if (!sh3_static_enabled || g_vm.cycles <= 0) {
        sh3_total_cycles += limit;
    }

    return limit;
}

void reset_all_timers() {
    for (int i = 0; i < 3; ++i) {
        m_timer[i].init(0, tmu_cb);
        m_timer[i].timer_prescaler = 1 * ratio_multi;
        m_timer[i].prescale_counter = 0;
        m_timer[i].running = 0;
    }
    for (int i = 0; i < 4; ++i) {
        m_dma_timer[i].init(0, NULL);
        m_dma_timer[i].running = 0;
    }
    cave_blitter_delay.init(0, blit_cb);
    cave_blitter_delay.running = 0;
}
void test_blit_closer_than_tmu() {
    reset_all_timers();
    // Reset state
    blit_callback_fired = 0;
    tmu_callback_fired = 0;
    m_test_irq = 0;
    sh3_static_enabled = true;
    g_vm.cycles = 10000;
    m_sh4_icount = 10000;
    sh3_total_cycles = 0;

    // Blitter finishes in 500 cycles
    cave_blitter_delay.init(0, blit_cb);
    cave_blitter_delay.start(500, -1, 1, 0);

    // TMU finishes in 2000 cycles
    m_timer[0].init(0, tmu_cb);
    m_timer[0].timer_prescaler = 1 * ratio_multi;
    m_timer[0].prescale_counter = 0;
    m_timer[0].start(2000, -1, 1, 0);

    int burned = Sh3EventBoundedBlitterBurn(-1);
    printf("burned=%d\n", burned);
    assert(burned == 500);
    assert(g_vm.cycles == 9500);
    assert(m_sh4_icount == 9500);

    // Simulate recompiler block completion running timers
    sh4_run_timers(burned);
    assert(blit_callback_fired == 1);
    assert(tmu_callback_fired == 0);
    assert(m_test_irq == 0);
    printf("PASS: test_blit_closer_than_tmu\n");
}

void test_tmu_closer_than_blit() {
    reset_all_timers();
    blit_callback_fired = 0;
    tmu_callback_fired = 0;
    m_test_irq = 0;
    sh3_static_enabled = true;
    g_vm.cycles = 10000;
    m_sh4_icount = 10000;
    sh3_total_cycles = 0;

    // Blitter finishes in 5000 cycles
    cave_blitter_delay.init(0, blit_cb);
    cave_blitter_delay.start(5000, -1, 1, 0);

    // TMU finishes in 800 cycles
    m_timer[0].init(0, tmu_cb);
    m_timer[0].timer_prescaler = 1 * ratio_multi;
    m_timer[0].prescale_counter = 0;
    m_timer[0].start(800, -1, 1, 0);

    int burned = Sh3EventBoundedBlitterBurn(-1);
    // sh3_static_timer_allowance bounds to strictly before the event (800 - 1 = 799)
    assert(burned == 799);
    assert(g_vm.cycles == 10000 - 799);
    assert(m_sh4_icount == 10000 - 799);

    sh4_run_timers(burned);
    assert(blit_callback_fired == 0);
    assert(tmu_callback_fired == 0);

    // On the next 1 cycle (the actual instruction step), TMU fires!
    sh4_run_timers(1);
    assert(tmu_callback_fired == 1);
    assert(m_test_irq == 1);
    assert(blit_callback_fired == 0);
    printf("PASS: test_tmu_closer_than_blit\n");
}

void test_budget_closer_than_all() {
    reset_all_timers();
    blit_callback_fired = 0;
    tmu_callback_fired = 0;
    sh3_static_enabled = true;
    g_vm.cycles = 300;
    m_sh4_icount = 300;
    sh3_total_cycles = 0;

    cave_blitter_delay.init(0, blit_cb);
    cave_blitter_delay.start(5000, -1, 1, 0);

    m_timer[0].init(0, tmu_cb);
    m_timer[0].timer_prescaler = 1 * ratio_multi;
    m_timer[0].prescale_counter = 0;
    m_timer[0].start(2000, -1, 1, 0);

    int burned = Sh3EventBoundedBlitterBurn(-1);
    assert(burned == 300);
    assert(g_vm.cycles == 0);
    assert(m_sh4_icount == 0);

    sh4_run_timers(burned);
    assert(blit_callback_fired == 0);
    assert(tmu_callback_fired == 0);
    printf("PASS: test_budget_closer_than_all\n");
}

void test_normal_mode_accounting() {
    reset_all_timers();
    blit_callback_fired = 0;
    sh3_static_enabled = false;
    g_vm.cycles = 0;
    m_sh4_icount = 1000;
    sh3_total_cycles = 100;

    cave_blitter_delay.init(0, blit_cb);
    cave_blitter_delay.start(400, -1, 1, 0);

    m_timer[0].init(0, tmu_cb);
    m_timer[0].running = 0;

    int burned = Sh3EventBoundedBlitterBurn(-1);
    assert(burned == 400);
    assert(m_sh4_icount == 600);
    assert(sh3_total_cycles == 500); // in normal mode, added directly!
    printf("PASS: test_normal_mode_accounting\n");
}

void test_multistep_spin_convergence() {
    reset_all_timers();
    blit_callback_fired = 0;
    tmu_callback_fired = 0;
    m_test_irq = 0;
    sh3_static_enabled = true;
    g_vm.cycles = 20000;
    m_sh4_icount = 20000;
    sh3_total_cycles = 0;

    // Blitter finishes in 5000 cycles
    cave_blitter_delay.init(0, blit_cb);
    cave_blitter_delay.start(5000, -1, 1, 0);

    // TMU finishes in 1500 cycles
    m_timer[0].init(0, tmu_cb);
    m_timer[0].timer_prescaler = 1 * ratio_multi;
    m_timer[0].prescale_counter = 0;
    m_timer[0].start(1500, -1, 1, 0);

    // Step 1: Guest polls blitter -> burns up to TMU deadline (1499)
    int b1 = Sh3EventBoundedBlitterBurn(-1);
    assert(b1 == 1499);
    sh4_run_timers(b1);
    assert(blit_callback_fired == 0);
    assert(tmu_callback_fired == 0);

    // Step 2: Next instruction executes (1 cycle)
    sh4_run_timers(1);
    assert(tmu_callback_fired == 1);
    assert(m_test_irq == 1);
    assert(blit_callback_fired == 0);

    // Step 3: Service interrupt, reset IRQ, reprogram TMU for far future
    m_test_irq = 0;
    m_timer[0].start(50000, -1, 1, 0);

    // Step 4: Guest resumes polling blitter -> now blitter is closer! (3500 cycles left)
    int b2 = Sh3EventBoundedBlitterBurn(-1);
    assert(b2 == 3500);
    sh4_run_timers(b2);
    assert(blit_callback_fired == 1);

    // Step 5: Next poll sees blitter finished!
    int b3 = Sh3EventBoundedBlitterBurn(-1);
    assert(b3 == 0);

    printf("PASS: test_multistep_spin_convergence\n");
}

int main() {
    test_blit_closer_than_tmu();
    test_tmu_closer_than_blit();
    test_budget_closer_than_all();
    test_normal_mode_accounting();
    test_multistep_spin_convergence();
    printf("ALL EVENT-BOUNDED BURN TESTS PASSED!\n");
    return 0;
}
'''

with tempfile.TemporaryDirectory(prefix='sh3-burn-') as temp:
    exe = str(pathlib.Path(temp) / 'test')
    subprocess.run(['c++', '-O2', '-std=gnu++98', '-I' + str(ROOT / 'src/cpu/sh4'),
                    '-x', 'c++', '-', '-o', exe], input=code, text=True, check=True)
    subprocess.run([exe], check=True, timeout=30)
