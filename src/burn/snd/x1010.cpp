// Based on MAME sources by Luca Elia

#include "burnint.h"
#include "msm6295.h"
#include "x1010.h"

UINT8 *X1010SNDROM;
INT32 X1010_Arbalester_Mode = 0;

struct x1_010_info * x1_010_chip = NULL;

void x1010_sound_bank_w(UINT32 offset, UINT16 data)
{
#if defined FBNEO_DEBUG
	if (!DebugSnd_X1010Initted) bprintf(PRINT_ERROR, _T("x1010_sound_bank_w called without init\n"));
#endif

	//int banks = (memory_region_length( REGION_SOUND1 ) - 0x100000) / 0x20000;
	//if ( data >= banks ) {
	//	bprintf(PRINT_NORMAL, _T("invalid sound bank %04x\n"), data);
	//	data %= banks;
	//}
	memcpy(X1010SNDROM + offset * 0x20000, X1010SNDROM + 0x100000 + data * 0x20000, 0x20000);

	// backup sound bank index, need when game load status
	x1_010_chip->sound_banks[ offset ] = data;
}

UINT8 x1010_sound_read(UINT32 offset)
{
#if defined FBNEO_DEBUG
	if (!DebugSnd_X1010Initted) bprintf(PRINT_ERROR, _T("x1010_sound_read called without init\n"));
#endif

	offset ^= x1_010_chip->address;
	return x1_010_chip->reg[offset];
}

UINT16 x1010_sound_read_word(UINT32 offset)
{
#if defined FBNEO_DEBUG
	if (!DebugSnd_X1010Initted) bprintf(PRINT_ERROR, _T("x1010_sound_read_word called without init\n"));
#endif

	UINT16 ret;
	
	ret = x1_010_chip->HI_WORD_BUF[offset] << 8;
	ret += x1010_sound_read(offset);
	
	return ret;
}

void x1010_sound_update()
{
#if defined FBNEO_DEBUG
	if (!DebugSnd_X1010Initted) bprintf(PRINT_ERROR, _T("x1010_sound_update called without init\n"));
#endif

	INT16* pSoundBuf = pBurnSoundOut;
	memset(pSoundBuf, 0, nBurnSoundLen * sizeof(INT16) * 2);

	/* Hoist routing and fixed-point Q12 gains outside all sample loops */
	const INT32 g1 = (INT32)(x1_010_chip->gain[BURN_SND_X1010_ROUTE_1] * 4096.0 + 0.5);
	const INT32 g2 = (INT32)(x1_010_chip->gain[BURN_SND_X1010_ROUTE_2] * 4096.0 + 0.5);
	const INT32 d1 = x1_010_chip->output_dir[BURN_SND_X1010_ROUTE_1];
	const INT32 d2 = x1_010_chip->output_dir[BURN_SND_X1010_ROUTE_2];
	const INT32 g1L = ((d1 & BURN_SND_ROUTE_LEFT)  == BURN_SND_ROUTE_LEFT)  ? g1 : 0;
	const INT32 g1R = ((d1 & BURN_SND_ROUTE_RIGHT) == BURN_SND_ROUTE_RIGHT) ? g1 : 0;
	const INT32 g2L = ((d2 & BURN_SND_ROUTE_LEFT)  == BURN_SND_ROUTE_LEFT)  ? g2 : 0;
	const INT32 g2R = ((d2 & BURN_SND_ROUTE_RIGHT) == BURN_SND_ROUTE_RIGHT) ? g2 : 0;

	INT32 v1L[16], v1R[16], v2L[16], v2R[16];
	for (INT32 v = 0; v < 16; v++) {
		INT32 vb = v * VOL_BASE;
		v1L[v] = (vb * g1L) >> 12;
		v1R[v] = (vb * g1R) >> 12;
		v2L[v] = (vb * g2L) >> 12;
		v2R[v] = (vb * g2R) >> 12;
	}

	const float rate_div_sr = (float)x1_010_chip->rate / (float)nBurnSoundRate;

	X1_010_CHANNEL	*reg;
	INT32 ch, i, freq, mempos, div;
	INT8 *start, *end;
	UINT8 *env;
	UINT32 smp_offs, smp_step, env_offs, env_step, delta;

	for( ch = 0; ch < SETA_NUM_CHANNELS; ch++ ) {
		reg = (X1_010_CHANNEL *) & (x1_010_chip->reg[ch * sizeof(X1_010_CHANNEL)]);
		if( reg->status & 1 ) {	// Key On
			INT16 *buf = pSoundBuf;
			div = (reg->status&0x80) ? 1 : 0;
			if( (reg->status & 2) == 0 ) { // PCM sampling
				start    = (INT8*)( reg->start * 0x1000 + X1010SNDROM );
				mempos   = reg->start * 0x1000; // used only for bounds checking
				end      = (INT8*)((0x100 - reg->end) * 0x1000 + X1010SNDROM );
				INT32 vl_idx = (reg->volume >> 4) & 0xf;
				INT32 vr_idx = (reg->volume >> 0) & 0xf;
				if (!vl_idx) vl_idx = vr_idx;
				if (!vr_idx) vr_idx = vl_idx;
				const INT32 scaleL = v1L[vl_idx] + v2L[vr_idx];
				const INT32 scaleR = v1R[vl_idx] + v2R[vr_idx];
				smp_offs = x1_010_chip->smp_offset[ch];
				freq     = reg->frequency>>div;
				if( freq == 0 ) freq = 4;
				if( X1010_Arbalester_Mode && ch==0x0f && reg->start != 0xc0 && reg->start != 0xc8 )
					freq = 8;

				smp_step = (UINT32)(rate_div_sr * (float)(freq * (1 << FREQ_BASE_BITS)) * (1.0f / 8.0f));
				INT32 max_delta = (INT32)(end - start);
				INT32 ovf_delta = 0xfffff - mempos;
				if (ovf_delta < max_delta) max_delta = ovf_delta;

				if (max_delta <= 0) {
					reg->status &= 0xfe;
					continue;
				}

				for( i = 0; i < nBurnSoundLen; i++ ) {
					delta = smp_offs >> FREQ_BASE_BITS;
					if( (INT32)delta >= max_delta ) {
						reg->status &= 0xfe;
						break;
					}

					INT32 data = start[delta];
					INT32 nLeftSample  = (data * scaleL) >> 8;
					INT32 nRightSample = (data * scaleR) >> 8;
					nLeftSample  = BURN_SND_CLIP(nLeftSample);
					nRightSample = BURN_SND_CLIP(nRightSample);
					buf[0] = BURN_SND_CLIP(buf[0] + nLeftSample);
					buf[1] = BURN_SND_CLIP(buf[1] + nRightSample);
					buf += 2;

					smp_offs += smp_step;
				}
				x1_010_chip->smp_offset[ch] = smp_offs;

			} else { // Wave form
				start    = (INT8*) & (x1_010_chip->reg[reg->volume * 128 + 0x1000]);
				mempos   = reg->volume * 128 + 0x1000; // used only for bounds checking
				smp_offs = x1_010_chip->smp_offset[ch];
				freq     = ((reg->pitch_hi << 8) + reg->frequency)>>div;
				smp_step = (UINT32)(rate_div_sr * (float)(freq * (1 << FREQ_BASE_BITS)) * (1.0f / 512.0f));

				env      = (UINT8*) & (x1_010_chip->reg[reg->end * 128]);
				env_offs = x1_010_chip->env_offset[ch];
				env_step = (UINT32)(rate_div_sr * (float)(reg->start * (1 << ENV_BASE_BITS)) * (1.0f / 512.0f));

				if (mempos > 0x2000 - 0x80) {
					reg->status &= 0xfe;
					continue;
				}

				const INT32 oneshot = (reg->status & 4) != 0;
				for( i = 0; i < nBurnSoundLen; i++ ) {
					delta = env_offs >> ENV_BASE_BITS;
					if( oneshot && delta >= 0x80 ) {
						reg->status &= 0xfe;
						break;
					}

					UINT8 vol = env[delta & 0x7f];
					INT32 vl_idx = (vol >> 4) & 0xf;
					INT32 vr_idx = vol & 0xf;
					INT32 data = start[(smp_offs >> FREQ_BASE_BITS) & 0x7f];

					INT32 nLeftSample  = (data * (v1L[vl_idx] + v2L[vr_idx])) >> 8;
					INT32 nRightSample = (data * (v1R[vl_idx] + v2R[vr_idx])) >> 8;
					nLeftSample  = BURN_SND_CLIP(nLeftSample);
					nRightSample = BURN_SND_CLIP(nRightSample);
					buf[0] = BURN_SND_CLIP(buf[0] + nLeftSample);
					buf[1] = BURN_SND_CLIP(buf[1] + nRightSample);
					buf += 2;

					smp_offs += smp_step;
					env_offs += env_step;
				}

				x1_010_chip->smp_offset[ch] = smp_offs;
				x1_010_chip->env_offset[ch] = env_offs;
			}
		}
	}
}

void x1010Reset()
{
	x1_010_chip->sound_enable = 1; // enabled by default?
	memset (x1_010_chip->reg,         0, 0x2000);
	memset (x1_010_chip->HI_WORD_BUF, 0, 0x2000);
	memset (x1_010_chip->smp_offset,  0, SETA_NUM_CHANNELS * sizeof(INT32));
	memset (x1_010_chip->env_offset,  0, SETA_NUM_CHANNELS * sizeof(INT32));
	memset (x1_010_chip->sound_banks, 0, SETA_NUM_BANKS * sizeof(INT32));
}

void x1010Enable(INT32 data)
{
	x1_010_chip->sound_enable = data;
}

void x1010_sound_init(UINT32 base_clock, INT32 address)
{
	DebugSnd_X1010Initted = 1;
	
	x1_010_chip = (struct x1_010_info *) BurnMalloc( sizeof(struct x1_010_info) );

	memset(x1_010_chip, 0, sizeof(struct x1_010_info));

	x1_010_chip->base_clock = base_clock;
	x1_010_chip->rate = x1_010_chip->base_clock / 1024;
	x1_010_chip->address = address;
	
	x1_010_chip->gain[BURN_SND_X1010_ROUTE_1] = 1.00;
	x1_010_chip->gain[BURN_SND_X1010_ROUTE_2] = 1.00;
	x1_010_chip->output_dir[BURN_SND_X1010_ROUTE_1] = BURN_SND_ROUTE_BOTH;
	x1_010_chip->output_dir[BURN_SND_X1010_ROUTE_2] = BURN_SND_ROUTE_BOTH;
}

void x1010_set_route(INT32 nIndex, double nVolume, INT32 nRouteDir)
{
#if defined FBNEO_DEBUG
	if (!DebugSnd_X1010Initted) bprintf(PRINT_ERROR, _T("x1010_set_route called without init\n"));
	if (nIndex < 0 || nIndex > 1) bprintf(PRINT_ERROR, _T("x1010_set_route called with invalid index %i\n"), nIndex);
#endif

	x1_010_chip->gain[nIndex] = nVolume;
	x1_010_chip->output_dir[nIndex] = nRouteDir;
}

void x1010_scan(INT32 nAction,INT32 *pnMin)
{
#if defined FBNEO_DEBUG
	if (!DebugSnd_X1010Initted) bprintf(PRINT_ERROR, _T("x1010_scan called without init\n"));
#endif

	struct BurnArea ba;
	
	if (pnMin != NULL) {
		*pnMin =  0x029672;
	}
	
	if ( nAction & ACB_DRIVER_DATA ) {
		memset(&ba, 0, sizeof(ba));
		ba.Data	  = x1_010_chip;
		ba.nLen	  = sizeof(struct x1_010_info);
		ba.szName = "X1-010";
		BurnAcb(&ba);
	}
}

void x1010_exit()
{
#if defined FBNEO_DEBUG
	if (!DebugSnd_X1010Initted) bprintf(PRINT_ERROR, _T("x1010_exit called without init\n"));
#endif

	BurnFree(x1_010_chip);

	X1010_Arbalester_Mode = 0;

	DebugSnd_X1010Initted = 0;
}
