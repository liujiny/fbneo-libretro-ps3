void c169_roz_init(UINT8 *ram, UINT8 *control, UINT16 *bitmap);
void c169_roz_init_tiled(UINT8 *ram, UINT8 *control,
	UINT8 *gfx_rom, UINT32 gfx_size,
	UINT8 *mask_rom, UINT32 mask_size,
	void (*tile_cb)(INT32 *tile, INT32 *mask_tile, INT32 which));
void c169_roz_set_nb2_bank(const UINT8 *roz_bank, INT32 mode);
UINT16 c169_roz_get_line_pri_mask(INT32 line);
UINT16 c169_roz_get_band_pri_mask(INT32 y0, INT32 y1, const UINT8 *ctrl_override);
void c169_roz_draw(INT32 pri, INT32 line);
void c169_roz_draw_band(INT32 pri, INT32 y0, INT32 y1, const UINT8 *ctrl_override, const UINT8 *bank_override);
