void c169_roz_init(UINT8 *ram, UINT8 *control, UINT16 *bitmap);
void c169_roz_init_tiled(UINT8 *ram, UINT8 *control,
	UINT8 *gfx_rom, UINT32 gfx_size,
	UINT8 *mask_rom, UINT32 mask_size,
	void (*tile_cb)(INT32 *tile, INT32 *mask_tile, INT32 which));
void c169_roz_draw(INT32 pri, INT32 line);
