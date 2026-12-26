/***************************************************************************

    qs1000.c

    QS1000 device emulator.
	by Phil Bennett, with parts by iq_132 & dink
****************************************************************************

    The QS1000 is a 32-voice wavetable synthesizer, believed to be based on
    the OPTi 82C941. It contains an 8051 core, 256b of RAM and an (undumped)
    internal program ROM. The internal ROM can be bypassed in favour of an
    external ROM. Commands are issued to the chip via the 8051 serial port.

    The QS1000 can access 24Mb of sample ROM. To reduce demand on the CPU,
    instrument parameters such as playback rate, envelope and filter values
    are encoded in ROM and directly accessed by the wavetable engine.
    There are table entries for every note of every instrument.

    Registers
    =========

    [200] = Key on/off
            0 = Key on
            1 = ?
            2 = key off
    [201] = Address byte 0 (LSB)
    [202] = Address byte 1
    [203] = Address byte 2
    [204] = Pitch
    [205] = Pitch high byte? (Usually 0)
    [206] = Left volume
    [207] = Right volume
    [208] = Volume
    [209] = ?
    [20a] = ?
    [20b] = ?
    [20c] = ?
    [20d] = Velocity
    [20e] = Channel select
    [20f] = Modulation
    [210] = Modulation
    [211] = 0 - Select global registers?
            3 - Select channel registers?

    Velocity register values for MIDI range 0-127:

    01 01 01 01 01 01 01 02 02 03 03 04 04 05 05 06
    06 07 07 08 08 09 09 0A 0A 0B 0B 0C 0C 0D 0D 0E
    0E 0F 10 11 11 12 13 14 14 15 16 17 17 18 19 1A
    1A 1B 1C 1D 1D 1E 1F 20 20 21 22 23 23 24 25 26
    26 27 28 29 29 2A 2B 2C 2C 2D 2E 2F 2F 30 31 32
    35 38 3B 3E 41 44 47 4A 4D 50 4F 51 52 53 54 56
    57 58 59 5B 5C 5D 5E 60 61 62 63 65 66 67 6A 6B
    6C 6E 6F 70 71 73 74 75 76 78 79 7A 7B 7D 7E 7F

    (TODO: Other register values)

    This is the sequence of register writes used to play the Iron Fortress credit sound:

    [211] 0     Select global registers?
    [200] 1     ?
    [203] d6    Address byte 2
    [202] a9    Address byte 1
    [201] 1     Address byte 0
    [204] 80    Pitch
    [205] 0     ?
    [206] 80    Left volume
    [207] 80    Right volume
    [208] b3    Volume
    [209] 0     ?
    [20a] ff    ?
    [20b] 0     ?
    [20c] 0     ?
    [20d] 78    Velocity
    [211] 3     Select channel registers
    [20e] 0     Select channel
    [200] 0     Key on


    Sound Headers
    =============

    The address registers point to a 6 byte entry in the sound ROM:

    [019be0]
    097b 397f 1510
    ^    ^    ^
    |    |    |
    |    |    +----- Sound descriptor pointer
    |    +---------- ?
    +--------------- Playback frequency (fixed point value representing 24MHz clock periods)

    This in turn points to a 24 byte descriptor:

    [1510]:
    0 4502D 4508E 45F91 D0 7F 0F 2A 1F 90 00 FF
    ^ ^     ^     ^     ^  ^  ^  ^  ^  ^  ^  ^
    | |     |     |     |  |  |  |  |  |  |  |
    | |     |     |     |  |  |  |  |  |  |  +-- ?
    | |     |     |     |  |  |  |  |  |  +----- ?
    | |     |     |     |  |  |  |  |  +-------- ?
    | |     |     |     |  |  |  |  +----------- ?
    | |     |     |     |  |  |  +-------------- ?
    | |     |     |     |  |  +----------------- Bit 7: Format (0:PCM 1:ADPCM)
    | |     |     |     |  +-------------------- ?
    | |     |     |     +----------------------- ?
    | |     |     +----------------------------- Loop end address
    | |     +----------------------------------- Loop start address
    | +----------------------------------------- Start address
    +------------------------------------------- Address most-significant nibble (shared with loop addresses)

    * The unknown parameters are most likely envelope and filter parameters.
    * Is there a loop flag or do sounds loop indefinitely until stopped?


    TODO:
    * Looping is currently disabled
    * Figure out unknown sound header parameters
    * Figure out and implement envelopes and filters
    * Pitch bending
    * Dump the internal ROM

***************************************************************************/
#include "burnint.h"
#include "mcs51.h"
#include <math.h>

#define QS1000_CHANNELS       32
#define QS1000_ADDRESS_MASK   0x00ffffff

enum
{
	QS1000_KEYON   = 1,
	QS1000_PLAYING = 2,
	QS1000_ADPCM   = 4
};

#define QS1000_ACC_FRAC_BITS 26
#define QS1000_RELEASE_UNIT  (768 * 16)
#define QS1000_DECIMATION    10u

// for resampling
static INT32 qs1000_rate;
static UINT32 nSampleSize;
static INT32 nFractionalPosition;
static INT32 nPosition;
static INT16 *mixer_buffer_left;
static INT16 *mixer_buffer_right;
static INT32 (*pCPUTotalCycles)() = NULL;
static UINT32  nDACCPUMHZ = 0;

static double qs1000_mastervol;
static INT32 qs1000_mastervol_fp = 768;

// Modern MAME QS1000 89-step wrapping IMA ADPCM decoder with loop save/restore
struct qs1000_adpcm_ch
{
	INT32 m_signal;
	INT32 m_step;
	INT32 m_loop_signal;
	INT32 m_loop_step;
	INT32 m_saved;

	void reset()
	{
		m_signal = m_loop_signal = 0;
		m_step = m_loop_step = 0;
		m_saved = 0;
	}

	INT16 clock(UINT8 nibble)
	{
		static const INT32 step_table[89] =
		{
			7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31,
			34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
			157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544,
			598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878,
			2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
			6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818,
			18500, 20350, 22385, 24623, 27086, 29794, 32767
		};
		static const INT8 index_shift[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

		INT32 step = step_table[m_step];
		INT32 delta = (step >> 3) + ((nibble & 1) ? (step >> 2) : 0)
			+ ((nibble & 2) ? (step >> 1) : 0) + ((nibble & 4) ? step : 0);

		// Wraps at 16-bit signed boundary (matches modern MAME util::sext(..., 16))
		m_signal = (INT16)(m_signal + ((nibble & 8) ? -delta : delta));
		m_step += index_shift[nibble & 7];
		if (m_step < 0) m_step = 0;
		else if (m_step > 88) m_step = 88;
		return (INT16)m_signal;
	}

	void save()
	{
		if (!m_saved) {
			m_loop_signal = m_signal;
			m_loop_step = m_step;
			m_saved = 1;
		}
	}

	void restore()
	{
		m_signal = m_loop_signal;
		m_step = m_loop_step;
	}
};

struct qs1000_channel
{
	UINT32          m_acc;
	INT32           m_previous_sample_q6;
	INT32           m_adpcm_signal;
	UINT32          m_addr;
	UINT32          m_adpcm_addr;
	UINT32          m_loop_start;
	UINT32          m_loop_end;
	UINT16          m_freq;
	UINT16          m_flags;

	UINT16          m_env_addr;
	UINT16          m_env_period;
	UINT32          m_release_period;
	UINT32          m_env_remaining;
	UINT32          m_env_level; // 8.16 fixed point
	INT32           m_env_step;
	UINT8           m_env_target;

	UINT8           m_regs[16];
	qs1000_adpcm_ch m_adpcm;
};

static qs1000_channel m_channels[QS1000_CHANNELS];

static void (*qs1000_p1_out)(UINT8 data);
static void (*qs1000_p2_out)(UINT8 data);
static void (*qs1000_p3_out)(UINT8 data);
static UINT8 (*qs1000_p1_in)();
static UINT8 (*qs1000_p2_in)();
static UINT8 (*qs1000_p3_in)();

static UINT8 *sample_rom;
static UINT32 sample_len;

static UINT8 *banked_rom = NULL;

static UINT8 ram[0x100];
static UINT8 serial_data_in;
static UINT8 wave_regs[18];

static inline UINT8 read_byte(UINT32 address)
{
	if (address >= sample_len) return 0;

	return sample_rom[address];
}

static inline void set_envelope_target(qs1000_channel &chan, UINT8 target, UINT32 period)
{
	if (period == 0) period = 1;
	chan.m_env_target = target;
	chan.m_env_remaining = period;
	chan.m_env_step = (((INT32)target << 16) - (INT32)chan.m_env_level) / (INT32)period;
}

static inline void advance_envelope(qs1000_channel &chan, UINT32 samples)
{
	while (samples && (chan.m_flags & QS1000_PLAYING))
	{
		UINT32 adv = (samples < chan.m_env_remaining) ? samples : chan.m_env_remaining;
		chan.m_env_level = (UINT32)((INT32)chan.m_env_level + chan.m_env_step * (INT32)adv);
		chan.m_env_remaining -= adv;
		samples -= adv;

		if (!chan.m_env_remaining)
		{
			chan.m_env_level = (UINT32)chan.m_env_target << 16;
			if (!chan.m_env_target || !(chan.m_flags & QS1000_KEYON))
			{
				chan.m_flags &= ~QS1000_PLAYING;
			}
			else
			{
				chan.m_env_addr++;
				set_envelope_target(chan, read_byte(chan.m_env_addr), chan.m_env_period);
			}
		}
	}
}

static void sound_stream_update(INT16 *outputL, INT16 *outputR, int samples)
{
	INT32 mixL_stack[2048];
	INT32 mixR_stack[2048];

	while (samples > 0)
	{
		int chunk = (samples > 2048) ? 2048 : samples;
		memset(mixL_stack, 0, (size_t)chunk * sizeof(INT32));
		memset(mixR_stack, 0, (size_t)chunk * sizeof(INT32));

		// Iterate over voices and accumulate sample data
		for (int ch = 0; ch < QS1000_CHANNELS; ch++)
		{
			qs1000_channel &chan = m_channels[ch];
			if (!(chan.m_flags & QS1000_PLAYING)) continue;

			// Firmware writes reg 6 for right, reg 7 for left, reg 8 for volume, reg 0xd for velocity
			INT64 vol_vel = (INT64)chan.m_regs[8] * (INT64)chan.m_regs[0x0d];
			INT32 gainL = (INT32)((vol_vel * (INT64)chan.m_regs[7] * 256LL) / 32385LL);
			INT32 gainR = (INT32)((vol_vel * (INT64)chan.m_regs[6] * 256LL) / 32385LL);
			const INT32 silent = (gainL == 0 && gainR == 0);

			UINT8 pitch = chan.m_regs[4];
			UINT32 pitch_mul = (pitch & 0x80) ? (256u + 2u * (UINT32)(pitch & 0x7f)) : (256u - (UINT32)pitch);
			const UINT32 freq_step = (UINT32)chan.m_freq * pitch_mul * QS1000_DECIMATION;

			UINT32 addr = chan.m_addr;
			UINT32 acc = chan.m_acc;
			INT32 prev_q6 = chan.m_previous_sample_q6;
			const UINT32 loop_start = chan.m_loop_start;
			const UINT32 loop_end = chan.m_loop_end;
			const UINT32 loop_len = (loop_start <= loop_end) ? (loop_end - loop_start + 1u) : 0u;
			const UINT32 slen = sample_len;
			const UINT8 *srom = sample_rom;
			const int is_adpcm = (chan.m_flags & QS1000_ADPCM) != 0;

			for (int samp = 0; samp < chunk; samp++)
			{
				if (!(chan.m_flags & QS1000_PLAYING)) break;

				if (addr > loop_end)
				{
					if (loop_len == 0)
					{
						chan.m_flags &= ~QS1000_PLAYING;
						break;
					}
					addr = loop_start + ((addr - loop_end - 1u) % loop_len);
					if (is_adpcm)
					{
						chan.m_adpcm.restore();
						chan.m_adpcm_addr = loop_start - 1u;
					}
				}

				INT32 result_q6;
				if (is_adpcm)
				{
					UINT32 guard = 0;
					while (chan.m_adpcm_addr != addr)
					{
						if (++guard > 4096) {
							chan.m_adpcm_addr = addr;
							break;
						}
						chan.m_adpcm_addr++;
						if (chan.m_adpcm_addr == loop_start) {
							chan.m_adpcm.save();
						}
						UINT32 idx = chan.m_adpcm_addr >> 1;
						UINT8 data = (idx < slen) ? srom[idx] : 0;
						UINT8 nibble = (chan.m_adpcm_addr & 1) ? (data & 0x0f) : (data >> 4);
						chan.m_adpcm_signal = chan.m_adpcm.clock(nibble);
					}
					result_q6 = chan.m_adpcm_signal;
				}
				else
				{
					INT32 s8 = (addr < slen) ? ((INT32)srom[addr] - 128) : -128;
					result_q6 = s8 << 6;
				}

				if (!silent)
				{
					INT32 frac8 = (INT32)(acc >> (QS1000_ACC_FRAC_BITS - 8));
					INT32 interp_q6 = prev_q6 + (((result_q6 - prev_q6) * frac8) >> 8);
					INT32 env8 = (INT32)(chan.m_env_level >> 16);
					INT64 scaled = (INT64)interp_q6 * (INT64)env8;
					mixL_stack[samp] += (INT32)((scaled * (INT64)gainL) >> 25);
					mixR_stack[samp] += (INT32)((scaled * (INT64)gainR) >> 25);
				}

				acc += freq_step;
				UINT32 adv = acc >> QS1000_ACC_FRAC_BITS;
				if (adv) {
					prev_q6 = result_q6;
				}
				addr += adv;
				acc &= ((1u << QS1000_ACC_FRAC_BITS) - 1u);

				advance_envelope(chan, (chan.m_flags & QS1000_KEYON) ? adv : QS1000_DECIMATION);
			}

			chan.m_addr = addr;
			chan.m_acc = acc;
			chan.m_previous_sample_q6 = prev_q6;
		}

		for (int samp = 0; samp < chunk; samp++) {
			outputL[samp] = (INT16)BURN_SND_CLIP(mixL_stack[samp]);
			outputR[samp] = (INT16)BURN_SND_CLIP(mixR_stack[samp]);
		}

		outputL += chunk;
		outputR += chunk;
		samples -= chunk;
	}
}

// Streambuffer handling
static INT32 SyncInternal()
{
	return (INT32)(float)(nBurnSoundLen * (pCPUTotalCycles() / (nDACCPUMHZ / (nBurnFPS / 100.0000))));
}

static void UpdateStream(INT32 samples_len)
{
    if (samples_len > nBurnSoundLen) samples_len = nBurnSoundLen;

	INT32 nSamplesNeeded = ((((((qs1000_rate * 1000) / nBurnFPS) * samples_len) / nBurnSoundLen)) / 10) + 1;
	if (nBurnSoundRate < 44100) nSamplesNeeded += 2; // so we don't end up with negative nPosition below

    nSamplesNeeded -= nPosition;
    if (nSamplesNeeded <= 0) return;

	INT16   *lmix, *rmix;

	lmix = mixer_buffer_left  + 5 + nPosition;
	rmix = mixer_buffer_right + 5 + nPosition;

//	bprintf(0, _T("qs1000_sync: %d samples    frame %d\n"), nSamplesNeeded, nCurrentFrame);
	memset(lmix, 0, nSamplesNeeded * 2);
	memset(rmix, 0, nSamplesNeeded * 2);

	sound_stream_update(lmix, rmix, nSamplesNeeded);

    nPosition += nSamplesNeeded;
}


void qs1000_update(INT16 *outputs, INT32 samples_len)
{
	if (samples_len != nBurnSoundLen) {
		bprintf(0, _T("qs1000_update(): once per frame, please!\n"));
		return;
	}

	BurnSoundClear();

	INT32 nSamplesNeeded = ((((((qs1000_rate * 1000) / nBurnFPS) * samples_len) / nBurnSoundLen)) / 10) + 1;
	if (nBurnSoundRate < 44100) nSamplesNeeded += 2; // so we don't end up with negative nPosition below

	UpdateStream(nBurnSoundLen);

	INT16 *pBufL = mixer_buffer_left  + 5;
	INT16 *pBufR = mixer_buffer_right + 5;

	INT32 vfp = qs1000_mastervol_fp;
	for (INT32 i = (nFractionalPosition & 0xFFFF0000) >> 15; i < (samples_len << 1); i += 2, nFractionalPosition += nSampleSize) {
		INT32 idx = nFractionalPosition >> 16;
		INT32 frac = (nFractionalPosition >> 4) & 0x0fff;
		INT32 nTotalLeftSample  = INTERPOLATE4PS_16BIT(frac, (INT32)pBufL[idx - 3], (INT32)pBufL[idx - 2], (INT32)pBufL[idx - 1], (INT32)pBufL[idx]);
		INT32 nTotalRightSample = INTERPOLATE4PS_16BIT(frac, (INT32)pBufR[idx - 3], (INT32)pBufR[idx - 2], (INT32)pBufR[idx - 1], (INT32)pBufR[idx]);

		nTotalLeftSample  = BURN_SND_CLIP((nTotalLeftSample  * vfp) >> 8);
		nTotalRightSample = BURN_SND_CLIP((nTotalRightSample * vfp) >> 8);

		outputs[i + 0] = BURN_SND_CLIP(outputs[i + 0] + nTotalLeftSample);
		outputs[i + 1] = BURN_SND_CLIP(outputs[i + 1] + nTotalRightSample);
	}

	if (samples_len >= nBurnSoundLen) {
		INT32 nExtraSamples = nSamplesNeeded - (nFractionalPosition >> 16);

		for (INT32 i = -4; i < nExtraSamples; i++) {
			pBufL[i] = pBufL[(nFractionalPosition >> 16) + i];
			pBufR[i] = pBufR[(nFractionalPosition >> 16) + i];
		}

		nFractionalPosition &= 0xFFFF;

		nPosition = nExtraSamples;
	}
}


static void start_voice(int ch)
{
	qs1000_channel &chan = m_channels[ch];
	chan.m_flags = 0;

	UINT32 table_addr = (chan.m_regs[0x01] << 16) | (chan.m_regs[0x02] << 8) | chan.m_regs[0x03];

	// Fetch the sound information
	UINT16 freq = (read_byte(table_addr + 0) << 8) | read_byte(table_addr + 1);
	UINT16 base = (read_byte(table_addr + 4) << 8) | read_byte(table_addr + 5);

	// See Raccoon World and Wyvern Wings nullptr sound
	if (freq == 0)
		return;

	// Fetch the sample pointers and flags
	UINT8 byte0 = read_byte(base);

	UINT32 start_addr;
	start_addr  = byte0 << 16;
	start_addr |= read_byte(base + 1) << 8;
	start_addr |= read_byte(base + 2) << 0;
	start_addr &= QS1000_ADDRESS_MASK;

	UINT32 loop_start;
	loop_start = (byte0 & 0xf0) << 16;
	loop_start |= read_byte(base + 3) << 12;
	loop_start |= read_byte(base + 4) << 4;
	loop_start |= read_byte(base + 5) >> 4;
	loop_start &= QS1000_ADDRESS_MASK;

	UINT32 loop_end;
	loop_end = (byte0 & 0xf0) << 16;
	loop_end |= (read_byte(base + 5) & 0xf) << 16;
	loop_end |= read_byte(base + 6) << 8;
	loop_end |= read_byte(base + 7);
	loop_end &= QS1000_ADDRESS_MASK;

	UINT8 byte8 = read_byte(base + 8);

	// ADPCM addresses are nibbles; equal loop byte pointers or invalid loop play once
	const int adpcm = (byte8 & 0x08) != 0;
	const int no_loop = adpcm && (loop_start == loop_end);
	const UINT32 start = adpcm ? (start_addr << 1) : start_addr;
	const UINT32 loop = adpcm ? ((loop_start << 1) | (byte8 & 1)) : loop_start;
	const UINT32 end = adpcm ? ((loop_end << 1) | ((byte8 >> 1) & 1)) : loop_end;
	if (end < start)
		return;

	chan.m_acc = 0;
	chan.m_previous_sample_q6 = 0;
	chan.m_addr = start;
	chan.m_loop_start = (loop >= start && !no_loop) ? loop : (end + 1u);
	chan.m_loop_end = end;
	chan.m_freq = freq;
	chan.m_flags = QS1000_PLAYING | QS1000_KEYON;

	// Bytes 12-13 point to the ROM envelope curve, byte 11 is the initial level
	chan.m_env_addr = (UINT16)((read_byte(base + 12) << 8) | read_byte(base + 13));
	chan.m_env_period = (UINT16)(((UINT32)read_byte(base + 9) + 1u) * 128u);
	chan.m_release_period = ((UINT32)read_byte(base + 10) + 1u) * QS1000_RELEASE_UNIT;
	UINT8 init_lvl = read_byte(base + 11);
	chan.m_env_level = (UINT32)init_lvl << 16;
	UINT8 target = read_byte(chan.m_env_addr);
	if (target == init_lvl) {
		chan.m_env_addr++;
		target = read_byte(chan.m_env_addr);
	}
	set_envelope_target(chan, target, chan.m_env_period);

	if (adpcm)
	{
		chan.m_adpcm.reset();
		chan.m_adpcm_addr = start - 1u;
		chan.m_adpcm_signal = 0;
		chan.m_flags |= QS1000_ADPCM;
	}
}

void qs1000_wave_w(INT32 offset, UINT8 data)
{
	UpdateStream(SyncInternal());
	const int voice_page = (wave_regs[0x11] == 3);

	switch (offset)
	{
		case 0x00:
		{
			if (!voice_page) break;
			qs1000_channel &chan = m_channels[wave_regs[0xe] & (QS1000_CHANNELS - 1)];
			if (data == 0)
			{
				// Hard stop voice
				chan.m_flags = 0;
			}
			else if (data == 2)
			{
				// Key off -> begin fixed-slope release ramp to 0
				if (chan.m_flags & QS1000_KEYON)
				{
					chan.m_flags &= ~QS1000_KEYON;
					UINT32 period = (UINT32)(((UINT64)chan.m_env_level * (UINT64)chan.m_release_period) / (255u << 16));
					if (period < 1u) period = 1u;
					set_envelope_target(chan, 0, period);
				}
			}
			break;
		}

		case 0x0e:
		{
			wave_regs[offset] = data;
			if (!voice_page)
			{
				// Page 0: selecting a voice loads staged parameters and starts it
				int ch = data & (QS1000_CHANNELS - 1);
				memcpy(m_channels[ch].m_regs, wave_regs, 16);
				start_voice(ch);
			}
			break;
		}

		case 0x11:
			wave_regs[offset] = data;
			break;

		default:
		{
			if (voice_page)
			{
				if (offset >= 0 && offset < 16)
					m_channels[wave_regs[0xe] & (QS1000_CHANNELS - 1)].m_regs[offset] = data;
			}
			else
			{
				if (offset >= 0 && offset < 18)
					wave_regs[offset] = data;
			}
			break;
		}
	}
}

static UINT8 qs1000_read_port(INT32 port)
{
	if (port < 0x100) { // qs1000 internal ram
		return ram[port];
	}

	if (port >= 0x100 && port <= 0xffff) {
		if (banked_rom) return banked_rom[port];
	}

	switch (port)
	{
		case MCS51_PORT_P0:
			return 0xff;

		case MCS51_PORT_P1:
			return (qs1000_p1_in) ? qs1000_p1_in() : 0;

		case MCS51_PORT_P2:
			return (qs1000_p2_in) ? qs1000_p2_in() : 0;

		case MCS51_PORT_P3:
			return (qs1000_p3_in) ? qs1000_p3_in() : 0;
	}

	return 0;
}

static void qs1000_write_port(INT32 port, UINT8 data)
{
	if (port < 0x100) {
		ram[port] = data;
		return;
	}

	if (port >= 0x200 && port <= 0x211) {
		qs1000_wave_w(port & 0x1f, data);
		return;
	}

	switch (port)
	{
		case MCS51_PORT_P0: // not used
		return;

		case MCS51_PORT_P1:
			if (qs1000_p1_out) qs1000_p1_out(data);
		return;

		case MCS51_PORT_P2:
			if (qs1000_p2_out) qs1000_p2_out(data);
		return;

		case MCS51_PORT_P3:
			if (qs1000_p3_out) qs1000_p3_out(data);
		return;
	}
}

static UINT8 qs1000_rx_serial()
{
	return serial_data_in;
}

void qs1000_reset()
{
	mcs51Open(0);
	mcs51_reset();
	mcs51Close();

	memset (m_channels, 0, sizeof(m_channels));
	memset (ram, 0, sizeof(ram));
	memset (wave_regs, 0, sizeof(wave_regs));

	serial_data_in = 0;
}

void qs1000_init(UINT8 *program_rom, UINT8 *samples, INT32 samplesize)
{
	sample_rom = samples;
	sample_len = samplesize;

	i8052Init(0);
	mcs51Open(0);
	mcs51_set_program_data(program_rom);
	mcs51_set_write_handler(qs1000_write_port);
	mcs51_set_read_handler(qs1000_read_port);
	mcs51_set_serial_rx_callback(qs1000_rx_serial);
	mcs51Close();

	qs1000_p1_out = NULL;
	qs1000_p2_out = NULL;
	qs1000_p3_out = NULL;
	qs1000_p1_in = NULL;
	qs1000_p2_in = NULL;
	qs1000_p3_in = NULL;

	qs1000_mastervol = 3.00;
	qs1000_mastervol_fp = (INT32)(qs1000_mastervol * 256.0 + 0.5);

	// 10x decimated from 750 kHz -> 75000 Hz (exact 1250 samples/frame @ 60Hz)
	qs1000_rate = 24000000 / 320;
	mixer_buffer_left = (INT16*)BurnMalloc(2 * sizeof(INT16) * qs1000_rate);
	mixer_buffer_right = mixer_buffer_left + qs1000_rate;
	memset(mixer_buffer_left, 0, 2 * sizeof(INT16) * qs1000_rate);

	pCPUTotalCycles = mcs51TotalCycles;
	nDACCPUMHZ = 24000000 / 12;

	// for resampling
	nSampleSize = (UINT64)qs1000_rate * (1 << 16) / nBurnSoundRate;
	nFractionalPosition = 0;
	nPosition = 0;
}

void qs1000_exit()
{
	mcs51_exit();

	if (mixer_buffer_left) {
		BurnFree(mixer_buffer_left);
		mixer_buffer_left = mixer_buffer_right = NULL;
	}
}

void qs1000_scan(INT32 nAction, INT32 *)
{
	SCAN_VAR(m_channels);
	SCAN_VAR(ram);
	SCAN_VAR(serial_data_in);
	SCAN_VAR(wave_regs);

	if (nAction & ACB_WRITE) {
		nFractionalPosition = 0;
		nPosition = 0;
		memset(mixer_buffer_left, 0, 2 * sizeof(INT16) * qs1000_rate);
	}
}

void qs1000_set_volume(double volume)
{
	qs1000_mastervol = volume;
	qs1000_mastervol_fp = (INT32)(volume * 256.0 + 0.5);
}

void qs1000_set_write_handler(INT32 port, void (*handler)(UINT8))
{
	switch (port)
	{
		case 1: qs1000_p1_out = handler; return;
		case 2: qs1000_p2_out = handler; return;
		case 3: qs1000_p3_out = handler; return;
	}
}

void qs1000_set_read_handler(INT32 port, UINT8 (*handler)())
{
	switch (port)
	{
		case 1: qs1000_p1_in = handler; return;
		case 2: qs1000_p2_in = handler; return;
		case 3: qs1000_p3_in = handler; return;
	}
}

void qs1000_set_bankedrom(UINT8 *rom)
{
	UpdateStream(SyncInternal());
	banked_rom = rom;
}

void qs1000_serial_in(UINT8 data)
{
	serial_data_in = data;
	
	INT32 active = mcs51GetActive();
	
	if (active != 0)
	{
		mcs51Close();
		mcs51Open(0);
	}

	mcs51_set_irq_line(MCS51_RX_LINE, CPU_IRQSTATUS_ACK);
	mcs51_set_irq_line(MCS51_RX_LINE, CPU_IRQSTATUS_NONE);
	
	if (active != 0)
	{
		mcs51Close();
		mcs51Open(active);
	}
}

void qs1000_set_irq(int state)
{
	INT32 active = mcs51GetActive();

	if (active != 0)
	{
		mcs51Close();
		mcs51Open(0);
	}
	
	mcs51_set_irq_line(MCS51_INT1_LINE, state ? CPU_IRQSTATUS_ACK : CPU_IRQSTATUS_NONE);
	
	if (active != 0)
	{
		mcs51Close();
		mcs51Open(active);
	}
}

