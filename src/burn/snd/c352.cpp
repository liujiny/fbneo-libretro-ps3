// license:BSD-3-Clause
// copyright-holders:R. Belmont, superctr
/*
    c352.c - Namco C352 custom PCM chip emulation
    v2.0
    By R. Belmont
    Rewritten and improved by superctr
    Additional code by cync and the hoot development team

    Thanks to Cap of VivaNonno for info and The_Author for preliminary reverse-engineering

    Chip specs:
    32 voices
    Supports 8-bit linear and 8-bit muLaw samples
    Output: digital, 16 bit, 4 channels
    Output sample rate is the input clock / (288 * 2).
 */

#include "burnint.h"
#include "c352.h"
#include <stddef.h>

enum
{
	C352_FLG_BUSY       = 0x8000,   // channel is busy
	C352_FLG_KEYON      = 0x4000,   // Keyon
	C352_FLG_KEYOFF     = 0x2000,   // Keyoff
	C352_FLG_LOOPTRG    = 0x1000,   // Loop Trigger
	C352_FLG_LOOPHIST   = 0x0800,   // Loop History
	C352_FLG_FM         = 0x0400,   // Frequency Modulation
	C352_FLG_PHASERL    = 0x0200,   // Rear Left invert phase 180 degrees
	C352_FLG_PHASEFL    = 0x0100,   // Front Left invert phase 180 degrees
	C352_FLG_PHASEFR    = 0x0080,   // invert phase 180 degrees (e.g. flip sign of sample)
	C352_FLG_LDIR       = 0x0040,   // loop direction
	C352_FLG_LINK       = 0x0020,   // "long-format" sample (can't loop, not sure what else it means)
	C352_FLG_NOISE      = 0x0010,   // play noise instead of sample
	C352_FLG_MULAW      = 0x0008,   // sample is mulaw instead of linear 8-bit PCM
	C352_FLG_FILTER     = 0x0004,   // don't apply filter
	C352_FLG_REVLOOP    = 0x0003,   // loop backwards
	C352_FLG_LOOP       = 0x0002,   // loop forward
	C352_FLG_REVERSE    = 0x0001    // play sample backwards
};

struct c352_voice_t
{
	UINT32 pos;
	UINT32 counter;

	INT16 sample;
	INT16 last_sample;

	UINT16 vol_f;
	UINT16 vol_r;
	UINT8 curr_vol[4];

	UINT16 freq;
	UINT16 flags;

	UINT16 wave_bank;
	UINT16 wave_start;
	UINT16 wave_end;
	UINT16 wave_loop;
};

static INT32 m_sample_rate;

static c352_voice_t m_c352_v[32];

static INT16 m_mulawtab[256];

static UINT16 m_random;
static UINT16 m_control; // control flags, purpose unknown.

static INT8 *m_rom;
static INT32 m_romsize;
static INT32 m_rom_nb2_map;

#include "stream.h"
static Stream stream;

void c352_set_nb2_rom_map(INT32 enable)
{
	m_rom_nb2_map = enable;
}

void c352_set_sync(INT32 (*pCPUCyclesCB)(), INT32 nCPUMhz)
{
	stream.set_buffered(pCPUCyclesCB, nCPUMhz);
}

static void c352_update_INT(INT16 **streams, INT32 samples)
{
	INT16 *buffer_fl = streams[0];
	INT16 *buffer_fr = streams[1];

	int active[32];
	int num_active = 0;

	for (int j = 0; j < 32; j++)
	{
		if (m_c352_v[j].flags & C352_FLG_BUSY)
			active[num_active++] = j;
	}

	if (num_active == 0)
	{
		memset(buffer_fl, 0, (size_t)samples * sizeof(INT16));
		memset(buffer_fr, 0, (size_t)samples * sizeof(INT16));
		return;
	}

	INT32 mix_l[512];
	INT32 mix_r[512];
	const INT8 *const rom = m_rom;
	const UINT32 romsize = (UINT32)m_romsize;
	const INT32 nb2_map = m_rom_nb2_map;
	const INT16 *const mulaw = m_mulawtab;

	INT32 done = 0;
	while (done < samples)
	{
		INT32 chunk = samples - done;
		if (chunk > 512) chunk = 512;

		memset(mix_l, 0, (size_t)chunk * sizeof(INT32));
		memset(mix_r, 0, (size_t)chunk * sizeof(INT32));

		for (int k = 0; k < num_active; k++)
		{
			c352_voice_t &v = m_c352_v[active[k]];
			UINT16 flags = v.flags;
			if (!(flags & C352_FLG_BUSY))
				continue;

			UINT32 pos = v.pos;
			UINT32 counter = v.counter;
			INT32 sample = v.sample;
			INT32 last_sample = v.last_sample;
			const UINT32 freq = v.freq;
			const UINT16 wave_end = v.wave_end;
			const UINT16 wave_loop = v.wave_loop;
			const UINT16 wave_start = v.wave_start;
			const INT32 tgt_l = v.vol_f >> 8;
			const INT32 tgt_r = v.vol_f & 0xff;
			INT32 vol_l = v.curr_vol[0];
			INT32 vol_r = v.curr_vol[1];
			const bool no_filter = (flags & C352_FLG_FILTER) != 0;
			const bool phase_l = (flags & C352_FLG_PHASEFL) != 0;
			const bool phase_r = (flags & C352_FLG_PHASEFR) != 0;
			const bool is_noise = (flags & C352_FLG_NOISE) != 0;
			const bool is_mulaw = (flags & C352_FLG_MULAW) != 0;
			const bool is_rev_loop = ((flags & C352_FLG_LOOP) && (flags & C352_FLG_REVERSE));
			const INT32 pos_step = (flags & C352_FLG_REVERSE) ? -1 : 1;

			for (INT32 i = 0; i < chunk; i++)
			{
				UINT32 next_counter = counter + freq;

				if (next_counter & 0x10000u)
				{
					last_sample = sample;
					if (is_noise)
					{
						m_random = (m_random >> 1) ^ ((-(m_random & 1)) & 0xfff6);
						sample = (INT16)m_random;
					}
					else
					{
						INT8 raw = 0;
						UINT32 rpos = pos;
						if (nb2_map)
						{
							if (rpos < 0x1000000u)
							{
								if (rpos & 0x200000u)
								{
									if (!(rpos & 0xc00000u) && rpos < romsize)
										raw = rom[rpos];
								}
								else
								{
									rpos = ((rpos & 0x800000u) >> 2) | (rpos & 0x1fffffu);
									if (rpos < romsize)
										raw = rom[rpos];
								}
							}
						}
						else if (rpos < romsize)
						{
							raw = rom[rpos];
						}

						sample = is_mulaw ? (INT32)mulaw[(UINT8)raw] : ((INT32)raw << 8);

						UINT16 pos16 = (UINT16)(pos & 0xffffu);
						if (!is_rev_loop)
						{
							if (pos16 == wave_end)
							{
								if ((flags & C352_FLG_LINK) && (flags & C352_FLG_LOOP))
								{
									pos = ((UINT32)wave_start << 16) | wave_loop;
									flags |= C352_FLG_LOOPHIST;
								}
								else if (flags & C352_FLG_LOOP)
								{
									pos = (pos & 0xff0000u) | wave_loop;
									flags |= C352_FLG_LOOPHIST;
								}
								else
								{
									flags |= C352_FLG_KEYOFF;
									flags &= ~C352_FLG_BUSY;
									sample = 0;
								}
							}
							else
							{
								pos += pos_step;
							}
						}
						else
						{
							if ((flags & C352_FLG_LDIR) && pos16 == wave_loop)
								flags &= ~C352_FLG_LDIR;
							else if (!(flags & C352_FLG_LDIR) && pos16 == wave_end)
								flags |= C352_FLG_LDIR;
							pos += (flags & C352_FLG_LDIR) ? -1 : 1;
						}
					}
				}

				if ((next_counter ^ counter) & 0x18000u)
				{
					if (vol_l != tgt_l) vol_l += (vol_l > tgt_l) ? -1 : 1;
					if (vol_r != tgt_r) vol_r += (vol_r > tgt_r) ? -1 : 1;
				}

				counter = next_counter & 0xffffu;

				INT32 s = no_filter ? sample : (last_sample + (((INT32)counter * (sample - last_sample)) >> 16));
				mix_l[i] += ((phase_l ? -s : s) * vol_l) >> 8;
				mix_r[i] += ((phase_r ? -s : s) * vol_r) >> 8;

				if (!(flags & C352_FLG_BUSY))
					break;
			}

			v.pos = pos;
			v.counter = counter;
			v.sample = (INT16)sample;
			v.last_sample = (INT16)last_sample;
			v.curr_vol[0] = (UINT8)vol_l;
			v.curr_vol[1] = (UINT8)vol_r;
			v.flags = flags;
		}

		for (INT32 i = 0; i < chunk; i++)
		{
			buffer_fl[done + i] = (INT16)(mix_l[i] >> 3);
			buffer_fr[done + i] = (INT16)(mix_r[i] >> 3);
		}
		done += chunk;
	}
}

void c352_update(INT16 *output, INT32 samples_len)
{
	if (samples_len != nBurnSoundLen) {
		bprintf(0, _T("c352_update(): once per frame, please!\n"));
		return;
	}

	stream.render(output, samples_len);
}

UINT16 c352_read(unsigned long address)
{
	static const int reg_map[8] =
	{
		offsetof(c352_voice_t, vol_f) / sizeof(UINT16),
		offsetof(c352_voice_t, vol_r) / sizeof(UINT16),
		offsetof(c352_voice_t, freq) / sizeof(UINT16),
		offsetof(c352_voice_t, flags) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_bank) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_start) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_end) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_loop) / sizeof(UINT16),
	};

	if (address < 0x100) {
		int ch = (int)(address >> 3);
		int reg = (int)(address & 7);
		/* Coalesce status polls to avoid per-sample 84 kHz stream syncs */
		if (reg == 3 && (m_c352_v[ch].flags & C352_FLG_BUSY))
			stream.update_min(32);
		return *((UINT16*)&m_c352_v[ch] + reg_map[reg]);
	}
	else if (address == 0x200)
		return m_control;
	else
		return 0;
}

void c352_write(unsigned long address, unsigned short val)
{
	static const int reg_map[8] =
	{
		offsetof(c352_voice_t, vol_f) / sizeof(UINT16),
		offsetof(c352_voice_t, vol_r) / sizeof(UINT16),
		offsetof(c352_voice_t, freq) / sizeof(UINT16),
		offsetof(c352_voice_t, flags) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_bank) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_start) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_end) / sizeof(UINT16),
		offsetof(c352_voice_t, wave_loop) / sizeof(UINT16),
	};

	if (address < 0x100)
	{
		int ch = (int)(address >> 3);
		int reg = (int)(address & 7);
		/* Coalesce burst parameter writes across channels into >=64-sample (~0.76ms) slices */
		if ((m_c352_v[ch].flags & C352_FLG_BUSY) && (reg == 0 || reg == 2 || reg == 3))
			stream.update_min(64);
		*((UINT16*)&m_c352_v[ch] + reg_map[reg]) = val;
	}
	else if (address == 0x200)
	{
		m_control = val;
	}
	else if (address == 0x202) // execute keyons/keyoffs
	{
		stream.update_min(16);
		for (int i = 0; i < 32; i++)
		{
			if (m_c352_v[i].flags & C352_FLG_KEYON)
			{
				m_c352_v[i].pos = (m_c352_v[i].wave_bank << 16) | m_c352_v[i].wave_start;

				m_c352_v[i].sample = 0;
				m_c352_v[i].last_sample = 0;
				m_c352_v[i].counter = 0xffff;

				m_c352_v[i].flags |= C352_FLG_BUSY;
				m_c352_v[i].flags &= ~(C352_FLG_KEYON | C352_FLG_LOOPHIST);

				m_c352_v[i].curr_vol[0] = m_c352_v[i].curr_vol[1] = 0;
				m_c352_v[i].curr_vol[2] = m_c352_v[i].curr_vol[3] = 0;

			}
			if (m_c352_v[i].flags & C352_FLG_KEYOFF)
			{
				m_c352_v[i].flags &= ~(C352_FLG_BUSY | C352_FLG_KEYOFF);
				m_c352_v[i].counter = 0xffff;
			}
		}
	}
}

void c352_init(INT32 clock, INT32 divider, UINT8 *c352_rom, INT32 c352_romsize, INT32 AddToStream)
{
	m_sample_rate = clock / divider; //48384000/2/288 = 84000 (nb1) -dink
	m_rom = (INT8*)c352_rom;
	m_romsize = c352_romsize;
	m_rom_nb2_map = 0;

	stream.init(m_sample_rate, nBurnSoundRate, 2, AddToStream, c352_update_INT);

	// generate mulaw table (Output similar to namco's VC emulator)
	int j = 0;
	for (int i = 0; i < 128; i++)
	{
		m_mulawtab[i] = j << 5;
		if (i < 16)
			j += 1;
		else if (i < 24)
			j += 2;
		else if (i < 48)
			j += 4;
		else if (i < 100)
			j += 8;
		else
			j += 16;
	}
	for (int i = 0; i < 128; i++)
		m_mulawtab[i + 128] = (~m_mulawtab[i]) & 0xffe0;
}

void c352_exit()
{
	m_rom_nb2_map = 0;
	stream.exit();
}

void c352_scan(INT32 nAction, INT32 *)
{
	SCAN_VAR(m_random);
	SCAN_VAR(m_control);
	SCAN_VAR(m_c352_v);

	if (nAction & ACB_WRITE && ~nAction & ACB_RUNAHEAD) {
		// nothing
	}
}

void c352_reset()
{
	// clear all channels states
	memset(m_c352_v, 0, sizeof(c352_voice_t) * 32);

	// init noise generator
	m_random = 0x1234;
	m_control = 0;
}

