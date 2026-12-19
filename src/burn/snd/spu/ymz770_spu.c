/* 5th SPU audio worker for YMZ770C / YMZ774 + MPEG AMM decoding.
 * Driven by a 128B lock-line reservation doorbell (mfc_getllar + MFC_LLR_LOST_EVENT | MFC_DECREMENTER_EVENT).
 */
#include <spu_intrinsics.h>
#include <spu_mfcio.h>
#include <sys/spu_thread.h>
#include <stdint.h>

#include "ymz770_spu_core.h"

#define YMZ_BELL_DEC_TICKS 79800u /* ~1 ms fallback wake @ 79.8 MHz SPU timebase */

static struct YmzSpuSetup g_setup __attribute__((aligned(128)));
static struct YmzSpuBell  g_bell  __attribute__((aligned(128)));
static struct YmzSpuEcho  g_echo  __attribute__((aligned(128)));
static YmzSpuCore         g_core  __attribute__((aligned(128)));

static inline void ymz_echo_put(uint64_t echo_ea) {
    mfc_putf(&g_echo, echo_ea, sizeof(g_echo), 0, 0, 0);
    mfc_write_tag_mask(1u << 0);
    mfc_read_tag_status_all();
}

int main(uint64_t arg_bell, uint64_t arg_echo, uint64_t arg_setup, uint64_t arg4) {
    (void)arg4;
    const uint64_t bell_ea = arg_bell;
    const uint64_t echo_ea = arg_echo;

    /* Fetch static setup struct once */
    ymz_dma_get(&g_setup, (uint32_t)arg_setup, sizeof(g_setup));
    ymz_core_init(&g_core, &g_setup);

    memset(&g_echo, 0, sizeof(g_echo));
    g_echo.state = YMZ_SPU_RUNNING;
    g_echo.seq = 0;
    g_echo.status = (g_setup.magic == YMZ_SPU_MAGIC) ? 0u : 1u;
    ymz_echo_put(echo_ea);

    spu_write_event_mask(MFC_LLR_LOST_EVENT | MFC_DECREMENTER_EVENT);
    spu_write_event_ack(MFC_LLR_LOST_EVENT | MFC_DECREMENTER_EVENT);
    spu_write_decrementer(YMZ_BELL_DEC_TICKS);

    uint32_t last_seq = 0;
    for (;;) {
        mfc_getllar(&g_bell, bell_ea, 0, 0);
        (void)mfc_read_atomic_status();

        if (g_bell.quit || g_bell.cmd == YMZ_CMD_QUIT)
            break;

        if (g_bell.seq == last_seq) {
            uint32_t ev = spu_read_event_status();
            spu_write_event_ack(ev);
            if (ev & MFC_DECREMENTER_EVENT)
                spu_write_decrementer(YMZ_BELL_DEC_TICKS);
            continue;
        }

        spu_write_decrementer(0xffffffffu);
        uint32_t t0 = spu_read_decrementer();

        uint32_t st = ymz_core_execute_cmd(&g_core, &g_bell, &g_echo);

        uint32_t t1 = spu_read_decrementer();
        last_seq = g_bell.seq;
        g_echo.state = YMZ_SPU_RUNNING;
        g_echo.status = st;
        g_echo.spu_ticks = t0 - t1;
        g_echo.seq = last_seq;
        ymz_echo_put(echo_ea);

        if (spu_stat_event_status()) {
            uint32_t stale = spu_read_event_status();
            spu_write_event_ack(stale);
        }
        spu_write_decrementer(YMZ_BELL_DEC_TICKS);
    }

    g_echo.state = YMZ_SPU_EXITED;
    ymz_echo_put(echo_ea);
    sys_spu_thread_exit(0);
    return 0;
}
