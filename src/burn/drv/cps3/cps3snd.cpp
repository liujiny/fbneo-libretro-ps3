#include "cps3.h"

// CPS-3 sound emulation by Philip Bennett

#define CPS3_VOICES		16

#define CPS3_SND_INT_RATE		(nBurnFPS / 100)
#define CPS3_SND_RATE			(42954500 / 3 / 384)
#define CPS3_SND_BUFFER_SIZE	(CPS3_SND_RATE / CPS3_SND_INT_RATE)
#define CPS3_SND_LINEAR_SHIFT	12

typedef struct {
	UINT16 regs[16];
	UINT32 pos;
	UINT16 frac;
} cps3_voice;

typedef struct {
	cps3_voice voice[CPS3_VOICES];
	UINT16 key;

	UINT8 * rombase;
	UINT32 delta;
	
	double gain[2];
	INT32 output_dir[2];

} cps3snd_chip;

static cps3snd_chip * chip;

UINT8 __fastcall cps3SndReadByte(UINT32 addr)
{
	addr &= 0x000003ff;
	bprintf(PRINT_NORMAL, _T("SND Attempt to read byte value of location %8x\n"), addr);
	return 0;
}

UINT16 __fastcall cps3SndReadWord(UINT32 addr)
{
	addr &= 0x000003ff;
	
	if (addr < 0x200)	{
		return chip->voice[addr >> 5].regs[(addr>>1) & 0xf];
	} else
	if (addr == 0x200)	{
		return chip->key;
	} else

	bprintf(PRINT_NORMAL, _T("SND Attempt to read word value of location %8x\n"), addr);
	return 0;
}

UINT32 __fastcall cps3SndReadLong(UINT32 addr)
{
	addr &= 0x000003ff;
	
	bprintf(PRINT_NORMAL, _T("SND Attempt to read long value of location %8x\n"), addr);
	return 0;
}

void __fastcall cps3SndWriteByte(UINT32 addr, UINT8 data)
{
	addr &= 0x000003ff;
	bprintf(PRINT_NORMAL, _T("SND Attempt to write byte value %2x to location %8x\n"), data, addr);
}

void __fastcall cps3SndWriteWord(UINT32 addr, UINT16 data)
{
	addr &= 0x000003ff;
	
	if (addr < 0x200) {
		chip->voice[addr >> 5].regs[(addr>>1) & 0xf] = data;
		//bprintf(PRINT_NORMAL, _T("SND Attempt to write word value %4x to Chip[%02d][%02d] %s\n"), data, addr >> 5, (addr>>2) & 7, (addr & 0x02) ? "lo" : "hi" );
	} else
	if (addr == 0x200) {
		UINT16 key = data;
		for (INT32 i = 0; i < CPS3_VOICES; i++) {
			// Key off -> Key on
			if ((key & (1 << i)) && !(chip->key & (1 << i)))	{
				chip->voice[i].frac = 0;
				chip->voice[i].pos = 0;
			}
		}
		chip->key = key;
	} else
		bprintf(PRINT_NORMAL, _T("SND Attempt to write word value %4x to location %8x\n"), data, addr);
	
}

void __fastcall cps3SndWriteLong(UINT32 addr, UINT32 data)
{
	//addr &= 0x000003ff;
	if (addr == 0x240e0210) return; // NOP (jojoba*)
	bprintf(PRINT_NORMAL, _T("SND Attempt to write long value %8x to location %8x\n"), data, addr);
}

INT32 cps3SndInit(UINT8 * sndrom)
{
	chip = (cps3snd_chip *)BurnMalloc( sizeof(cps3snd_chip) );
	if ( chip ) {
		memset( chip, 0, sizeof(cps3snd_chip) );
		chip->rombase = sndrom;
		
		/* 
		 * CPS-3 Sound chip clock: 42954500 / 3 / 384 = 37286.89
		 * Sound interupt 80Hz 
		 */
		
		if (nBurnSoundRate) {
			//chip->delta = 37286.9 / nBurnSoundRate;
			chip->delta = (CPS3_SND_BUFFER_SIZE << CPS3_SND_LINEAR_SHIFT) / nBurnSoundLen;
			//bprintf(0, _T("BurnSnd %08x, %d, %d\n"), chip->delta, chip->burnlen, nBurnSoundLen);
		}
		
		chip->gain[BURN_SND_CPS3SND_ROUTE_1] = 1.00;
		chip->gain[BURN_SND_CPS3SND_ROUTE_2] = 1.00;
		chip->output_dir[BURN_SND_CPS3SND_ROUTE_1] = BURN_SND_ROUTE_LEFT;
		chip->output_dir[BURN_SND_CPS3SND_ROUTE_2] = BURN_SND_ROUTE_RIGHT;
		
		return 0;
	}
	return 1;
}

void cps3SndSetRoute(INT32 nIndex, double nVolume, INT32 nRouteDir)
{
	chip->gain[nIndex] = nVolume;
	chip->output_dir[nIndex] = nRouteDir;
}

void cps3SndReset()
{
}

void cps3SndExit()
{
	BurnFree( chip );
}

static INT32 s_cps3_mix_buf[4096 * 2];

void cps3SndUpdate()
{
	if (!pBurnSoundOut) {
		return;
	}

	const INT32 len = nBurnSoundLen;
	if (len <= 0)
		return;

	const UINT32 key = chip->key;
	if (key == 0) {
		BurnSoundClear();
		return;
	}

	/* Precompute Q12 integer route gains once per frame (eliminates per-sample
	 * INT->double->INT Load-Hit-Store pipeline flushes on Cell PPU). */
	const INT32 dir0 = chip->output_dir[BURN_SND_CPS3SND_ROUTE_1];
	const INT32 dir1 = chip->output_dir[BURN_SND_CPS3SND_ROUTE_2];
	const INT32 g0_q12 = (INT32)(chip->gain[BURN_SND_CPS3SND_ROUTE_1] * 4096.0 + 0.5);
	const INT32 g1_q12 = (INT32)(chip->gain[BURN_SND_CPS3SND_ROUTE_2] * 4096.0 + 0.5);
	const bool std_unity = (dir0 == BURN_SND_ROUTE_LEFT && dir1 == BURN_SND_ROUTE_RIGHT &&
	                        g0_q12 == 4096 && g1_q12 == 4096);

	if (len <= 4096) {
		memset(s_cps3_mix_buf, 0, (size_t)len * 2u * sizeof(INT32));
		const INT8 *base = (const INT8 *)chip->rombase;
		cps3_voice *vptr = &chip->voice[0];

		for (INT32 i = 0; i < CPS3_VOICES; i++, vptr++) {
			if (!(key & (1u << i)))
				continue;

			const UINT32 start = ((vptr->regs[ 3] << 16) | vptr->regs[ 2]) - 0x400000;
			const UINT32 end   = ((vptr->regs[11] << 16) | vptr->regs[10]) - 0x400000;
			const UINT32 loop  = ((vptr->regs[ 9] << 16) | vptr->regs[ 7]) - 0x400000;
			const UINT32 step  = (vptr->regs[ 6] * chip->delta) >> CPS3_SND_LINEAR_SHIFT;
			const UINT16 do_loop = vptr->regs[5];

			const INT32 vol_l = (INT16)vptr->regs[15];
			const INT32 vol_r = (INT16)vptr->regs[14];

			UINT32 pos = vptr->pos;
			UINT32 frac = vptr->frac;
			INT32 *mixp = s_cps3_mix_buf;

			if (std_unity) {
				if ((vol_l | vol_r) == 0) {
					for (INT32 j = 0; j < len; j++) {
						pos += (frac >> 12);
						frac &= 0xfff;
						if (start + pos >= end) {
							if (do_loop) pos = loop - start;
							else break;
						}
						frac += step;
					}
				} else {
					for (INT32 j = 0; j < len; j++) {
						pos += (frac >> 12);
						frac &= 0xfff;
						if (start + pos >= end) {
							if (do_loop) pos = loop - start;
							else break;
						}
						const INT32 sample = base[(start + pos) ^ 1];
						frac += step;
						/* buffer[0] = Right, buffer[1] = Left */
						mixp[0] += (sample * vol_r) >> 8;
						mixp[1] += (sample * vol_l) >> 8;
						mixp += 2;
					}
				}
			} else {
				const INT32 gl_v0 = ((dir0 & BURN_SND_ROUTE_LEFT)  == BURN_SND_ROUTE_LEFT)  ? g0_q12 : 0;
				const INT32 gr_v0 = ((dir0 & BURN_SND_ROUTE_RIGHT) == BURN_SND_ROUTE_RIGHT) ? g0_q12 : 0;
				const INT32 gl_v1 = ((dir1 & BURN_SND_ROUTE_LEFT)  == BURN_SND_ROUTE_LEFT)  ? g1_q12 : 0;
				const INT32 gr_v1 = ((dir1 & BURN_SND_ROUTE_RIGHT) == BURN_SND_ROUTE_RIGHT) ? g1_q12 : 0;
				for (INT32 j = 0; j < len; j++) {
					pos += (frac >> 12);
					frac &= 0xfff;
					if (start + pos >= end) {
						if (do_loop) pos = loop - start;
						else break;
					}
					const INT32 sample = base[(start + pos) ^ 1];
					frac += step;
					const INT32 s0 = (sample * vol_l) >> 8;
					const INT32 s1 = (sample * vol_r) >> 8;
					mixp[0] += ((s0 * gr_v0) >> 12) + ((s1 * gr_v1) >> 12);
					mixp[1] += ((s0 * gl_v0) >> 12) + ((s1 * gl_v1) >> 12);
					mixp += 2;
				}
			}

			vptr->pos = pos;
			vptr->frac = frac;
		}

		INT16 *out = (INT16 *)pBurnSoundOut;
		const INT32 *mixp = s_cps3_mix_buf;
		for (INT32 j = 0; j < len; j++, mixp += 2, out += 2) {
			out[0] = (INT16)BURN_SND_CLIP(mixp[0]);
			out[1] = (INT16)BURN_SND_CLIP(mixp[1]);
		}
		return;
	}

	/* Fallback for unusually large sound buffer (>4096 frames) */
	BurnSoundClear();
	INT8 * base = (INT8 *)chip->rombase;
	cps3_voice *vptr = &chip->voice[0];
	for (INT32 i = 0; i < CPS3_VOICES; i++, vptr++) {
		if (key & (1u << i)) {
			UINT32 start = ((vptr->regs[ 3] << 16) | vptr->regs[ 2]) - 0x400000;
			UINT32 end   = ((vptr->regs[11] << 16) | vptr->regs[10]) - 0x400000;
			UINT32 loop  = ((vptr->regs[ 9] << 16) | vptr->regs[ 7]) - 0x400000;
			UINT32 step  = (vptr->regs[ 6] * chip->delta) >> CPS3_SND_LINEAR_SHIFT;
			INT32 vol_l = (INT16)vptr->regs[15];
			INT32 vol_r = (INT16)vptr->regs[14];
			UINT32 pos = vptr->pos;
			UINT32 frac = vptr->frac;
			INT16 * buffer = (INT16 *)pBurnSoundOut;
			for (INT32 j = 0; j < len; j++) {
				pos += (frac >> 12);
				frac &= 0xfff;
				if (start + pos >= end) {
					if (vptr->regs[5]) pos = loop - start;
					else break;
				}
				INT32 sample = base[(start + pos) ^ 1];
				frac += step;
				INT32 nLeftSample = (sample * vol_l) >> 8;
				INT32 nRightSample = (sample * vol_r) >> 8;
				buffer[0] = (INT16)BURN_SND_CLIP(nRightSample + buffer[0]);
				buffer[1] = (INT16)BURN_SND_CLIP(nLeftSample + buffer[1]);
				buffer += 2;
			}
			vptr->pos = pos;
			vptr->frac = frac;
		}
	}
}

INT32 cps3SndScan(INT32 nAction)
{
	if (nAction & ACB_DRIVER_DATA) {
		
		SCAN_VAR( chip->voice );
		SCAN_VAR( chip->key );
		
	}
	return 0;
}

