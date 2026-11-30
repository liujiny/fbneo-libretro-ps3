/* emulation of Altera Cyclone EPIC12 FPGA programmed as a blitter */

void epic12_init(INT32 ram_size, UINT16 *ram, UINT8 *dippy);

/* cumulative time (mftb ticks) spent inside the blitter */
unsigned long long epic12_GetBlitTicks(void);
extern unsigned long long epic12_blit_calls, epic12_blit_skipped;
extern unsigned long long epic12_blit_pixels;
void epic12_exit();
void epic12_reset();
void epic12_scan(INT32 nAction, INT32 *pnMin);
void epic12_set_blitterdelay_method(INT32 delay_method); // 0 = accurate, !0 = ancient
void epic12_set_blitterdelay(INT32 delay, INT32 burn_cycles);
void epic12_set_blitterthreading(INT32 value);

void epic12_set_blitter_clipping_margin(INT32 c_margin_on); // for testing
void epic12_set_blitter_sleep_on_busy(INT32 busysleep_on); // for testing

void epic12_wait_blitterthread();
#if defined(__PS3__) && defined(EPIC12_PPU_WORKER) && EPIC12_PPU_WORKER
void epic12_drain_worker(); // Host barrier only; do not change emulated timers.
#endif
void epic12_draw_screen(UINT8 &recalc_palette);
UINT32 epic12_blitter_read(UINT32 offset); // 0x18000000 - 0x18000057
void epic12_blitter_write(UINT32 offset, UINT32 data);

#ifdef __cplusplus
extern "C" {
#endif
int cv1k_get_frame_nonzero_pixels(void);
unsigned epic12_get_blitter_commands(void);
double cv1k_get_frame_nonzero_ratio(void);
void cv1k_dump_frame_ppm(const char *path);
#ifdef __cplusplus
}
#endif

