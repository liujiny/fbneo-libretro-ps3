/* Portable C99 YMZ770C / YMZ774 audio engine + Stream resampler for Cell SPU and host diff tests.
 * Uses DMA hooks:
 *   ymz_dma_get(ls, ea, bytes)
 *   ymz_dma_put(ls, ea, bytes)
 * and reuses src/burn/snd/spu/mpeg_amm_spu.h for AMM decoding.
 */
#ifndef FBNEO_SND_SPU_YMZ770_SPU_CORE_H
#define FBNEO_SND_SPU_YMZ770_SPU_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "ymz770_spu_protocol.h"
#include "mpeg_amm_spu.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef YMZ_CH_CACHE_SAMPLES
#define YMZ_CH_CACHE_SAMPLES 256u /* 512 B (4 cache lines) per channel -> 8 KiB total in LS */
#endif
#define YMZ_CH_CACHE_MASK    (YMZ_CH_CACHE_SAMPLES - 1u)

#ifdef __SPU__
static inline void ymz_dma_get(void *ls, uint32_t ea, uint32_t bytes) {
    mfc_get(ls, ea, bytes, 0, 0, 0);
    mfc_write_tag_mask(1u << 0);
    mfc_read_tag_status_all();
}
static inline void ymz_dma_put(const void *ls, uint32_t ea, uint32_t bytes) {
    mfc_put((void *)ls, ea, bytes, 0, 0, 0);
    mfc_write_tag_mask(1u << 0);
    mfc_read_tag_status_all();
}
#else
void ymz_host_dma_get(void *ls, uint32_t ea, uint32_t bytes);
void ymz_host_dma_put(const void *ls, uint32_t ea, uint32_t bytes);
#define ymz_dma_get ymz_host_dma_get
#define ymz_dma_put ymz_host_dma_put
#endif

typedef struct YmzSpuCore {
    struct YmzSpuSetup setup;

    /* Chip registers */
    uint8_t  cur_reg, mute, doen, vlma, vlma1, bsl, cpl;
    int32_t  bank;
    uint32_t volinc[256];

    struct YmzChCtrl  channels[16];
    struct YmzSeqCtrl sequences[8];
    struct YmzSqcCtrl sqcs[8];

    /* Resampler state matching FBNeo Stream::render() */
    uint32_t sample_size;
    uint64_t frac_pos;
    int32_t  src_pos; /* == Stream::nPosition */
    uint32_t write_tail;
    uint32_t decode_calls;
    uint32_t nonzero_samples;

    /* Lazy-clear bitmask for channel AMM filter state (avoids 8 KB DMA on key-off) */
    uint16_t ch_needs_clear_mask;
    /* Per-channel PCM mini-cache tags (base sample index aligned to YMZ_CH_CACHE_SAMPLES, 0xffffffff = invalid) */
    uint32_t ch_cache_base[16];
    int16_t  ch_pcm_cache[16][YMZ_CH_CACHE_SAMPLES] __attribute__((aligned(128)));

    /* Single shared AMM decoder + dual ROM windows (sequencer + bitstream) */
    AmmDecoder amm_dec __attribute__((aligned(128)));
    AmmRomWin  amm_win __attribute__((aligned(128)));
    AmmRomWin  seq_win __attribute__((aligned(128)));

    /* Staging buffers (all 128B aligned for DMA) */
    int16_t    decode_pcm[0x1000] __attribute__((aligned(128)));
    struct YmzChBacking_FilterHalf {
        float    audio_buffer[2][32 * 32];
        int32_t  audio_buffer_pos[2];
        uint32_t pad[30];
    } filter_stage __attribute__((aligned(128)));

    /* Frame source mix buffer: index 0 is carry-over in_buffer[-1], indices 1..YMZ_SRC_BUF_MAX are current frame */
    int16_t src_buf_l[YMZ_SRC_BUF_MAX + 4] __attribute__((aligned(128)));
    int16_t src_buf_r[YMZ_SRC_BUF_MAX + 4] __attribute__((aligned(128)));

    /* Output PCM slot staging buffer (4 KiB) */
    int16_t pcm_out[YMZ_PCM_SLOT_MAX_FRAMES * 2] __attribute__((aligned(128)));

    /* Write log batch fetch staging (64 entries = 512 B) */
    struct YmzLogEntry log_batch[64] __attribute__((aligned(128)));

    /* Save/load state staging (2048 B) */
    struct YmzSpuStateBlob state_stage __attribute__((aligned(128)));
} YmzSpuCore;

static inline int32_t ymz_clip16(int32_t s) {
    if (s < -32768) return -32768;
    if (s > 32767) return 32767;
    return s;
}

static inline uint32_t ymz_ch_backing_ea(const YmzSpuCore *c, int ch) {
    return c->setup.ch_backing_ea + (uint32_t)ch * (uint32_t)sizeof(struct YmzChBacking);
}

static inline uint8_t ymz_rom_byte(YmzSpuCore *c, uint32_t offset) {
    return amm_rom_read8(&c->seq_win, offset & c->setup.rom_mask);
}

static inline uint32_t ymz_get_phrase_offs(YmzSpuCore *c, int phrase) {
    if (c->setup.chip_mode == 0u) {
        uint32_t p = (uint32_t)(4 * phrase);
        return ((uint32_t)ymz_rom_byte(c, p + 1u) << 16)
             | ((uint32_t)ymz_rom_byte(c, p + 2u) << 8)
             |  (uint32_t)ymz_rom_byte(c, p + 3u);
    } else {
        uint32_t p = (uint32_t)(4 * phrase);
        return ((((uint32_t)ymz_rom_byte(c, p) & 0x0fu) << 24)
              | ((uint32_t)ymz_rom_byte(c, p + 1u) << 16)
              | ((uint32_t)ymz_rom_byte(c, p + 2u) << 8)
              |  (uint32_t)ymz_rom_byte(c, p + 3u)) * 2u;
    }
}

static inline uint32_t ymz_get_seq_offs(YmzSpuCore *c, int sqn) {
    if (c->setup.chip_mode == 0u) {
        uint32_t p = (uint32_t)(4 * sqn) + 0x400u;
        return ((uint32_t)ymz_rom_byte(c, p + 1u) << 16)
             | ((uint32_t)ymz_rom_byte(c, p + 2u) << 8)
             |  (uint32_t)ymz_rom_byte(c, p + 3u);
    } else {
        uint32_t p = (uint32_t)(4 * sqn) + 0x2000u;
        return ((((uint32_t)ymz_rom_byte(c, p) & 0x0fu) << 24)
              | ((uint32_t)ymz_rom_byte(c, p + 1u) << 16)
              | ((uint32_t)ymz_rom_byte(c, p + 2u) << 8)
              |  (uint32_t)ymz_rom_byte(c, p + 3u)) * 2u;
    }
}

static inline uint32_t ymz774_get_sqc_offs_core(YmzSpuCore *c, int sqc) {
    uint32_t p = (uint32_t)(4 * sqc) + 0x6000u;
    return ((((uint32_t)ymz_rom_byte(c, p) & 0x0fu) << 24)
          | ((uint32_t)ymz_rom_byte(c, p + 1u) << 16)
          | ((uint32_t)ymz_rom_byte(c, p + 2u) << 8)
          |  (uint32_t)ymz_rom_byte(c, p + 3u)) * 2u;
}

static inline void ymz_core_reset(YmzSpuCore *c) {
    memset(c->channels, 0, sizeof(c->channels));
    for (int i = 0; i < 16; ++i) {
        c->channels[i].pan = 64;
        c->channels[i].pan1 = 64;
        c->ch_cache_base[i] = 0xffffffffu;
    }
    memset(c->sequences, 0, sizeof(c->sequences));
    memset(c->sqcs, 0, sizeof(c->sqcs));
    c->ch_needs_clear_mask = 0xffffu;
    c->frac_pos = 0;
    c->src_pos = 0;
    memset(c->src_buf_l, 0, sizeof(c->src_buf_l));
    memset(c->src_buf_r, 0, sizeof(c->src_buf_r));
}

static inline void ymz_core_init(YmzSpuCore *c, const struct YmzSpuSetup *setup) {
    memset(c, 0, sizeof(*c));
    c->setup = *setup;
    uint32_t rate_to = setup->sample_rate_to ? setup->sample_rate_to : 44100u;
    c->sample_size = (uint32_t)(((uint64_t)setup->sample_rate_from << 16) / (uint64_t)rate_to);
    amm_rom_win_init(&c->amm_win, setup->rom_ea, setup->rom_size);
    amm_rom_win_init(&c->seq_win, setup->rom_ea, setup->rom_size);
    for (int i = 0; i < 256; ++i) {
        if (i < 0x20)
            c->volinc[i] = (uint32_t)i;
        else
            c->volinc[i] = (uint32_t)((0x20 | (i & 0x1f)) << ((i >> 5) - 1));
    }
    ymz_core_reset(c);
}

static inline uint32_t ymz_core_playing_mask(const YmzSpuCore *c) {
    uint32_t m = 0;
    for (int i = 0; i < 16; ++i) {
        if (c->channels[i].is_playing) m |= (1u << i);
    }
    for (int i = 0; i < 8; ++i) {
        if (c->sequences[i].is_playing) m |= (1u << (16 + i));
    }
    return m;
}

#define YMZ_NOINLINE static __attribute__((noinline, unused))

YMZ_NOINLINE void ymz770_core_reg_write(YmzSpuCore *c, uint8_t reg, uint8_t data) {
    if (reg < 0x40u) {
        switch (reg) {
        case 0x00u:
            c->mute = data & 1u;
            c->doen = (data >> 1) & 1u;
            break;
        case 0x01u:
            c->vlma = data;
            break;
        case 0x02u:
            c->bsl = data & 7u;
            c->cpl = (data >> 4) & 7u;
            break;
        default:
            break;
        }
    } else if (reg < 0x60u) {
        int ch = (reg >> 2) & 0x07;
        switch (reg & 0x03u) {
        case 0:
            c->channels[ch].phrase = data;
            break;
        case 1:
            c->channels[ch].volume2 = data;
            c->channels[ch].volume = 128 << 17;
            break;
        case 2:
            c->channels[ch].pan = (uint8_t)(data << 3);
            break;
        case 3:
            if ((data & 6u) == 2u || ((data & 6u) == 6u && !c->channels[ch].is_playing)) {
                uint8_t phrase = (uint8_t)c->channels[ch].phrase;
                c->channels[ch].atbl = (int32_t)((ymz_rom_byte(c, (uint32_t)(4 * phrase)) >> 4) & 7u);
                c->channels[ch].pptr = (int32_t)(8u * ymz_get_phrase_offs(c, phrase));
                c->channels[ch].last_block = 0;
                c->channels[ch].is_playing = 1;
            } else if ((data & 6u) == 0u) {
                c->channels[ch].is_playing = 0;
            }
            c->channels[ch].loop = (data & 1u) ? 255u : 0u;
            break;
        }
    } else if (reg >= 0x80u) {
        int ch = (reg >> 4) & 0x07;
        switch (reg & 0x0fu) {
        case 0:
            c->sequences[ch].sequence = data;
            break;
        case 1:
            if ((data & 6u) == 2u || ((data & 6u) == 6u && !c->sequences[ch].is_playing)) {
                c->sequences[ch].offset = ymz_get_seq_offs(c, c->sequences[ch].sequence);
                c->sequences[ch].delay = 0;
                c->sequences[ch].is_playing = 1;
            } else if ((data & 6u) == 0u && c->sequences[ch].is_playing) {
                c->sequences[ch].is_playing = 0;
                for (int i = 0; i < 8; ++i) {
                    if (c->sequences[ch].stopchan & (1u << i))
                        c->channels[i].is_playing = 0;
                }
            }
            c->sequences[ch].loop = data & 1u;
            break;
        case 2:
            c->sequences[ch].timer = (uint16_t)((c->sequences[ch].timer & 0x00ffu) | ((uint16_t)data << 8));
            break;
        case 3:
            c->sequences[ch].timer = (uint16_t)((c->sequences[ch].timer & 0xff00u) | data);
            break;
        case 6:
            c->sequences[ch].stopchan = data;
            break;
        default:
            break;
        }
    }
}

YMZ_NOINLINE void ymz774_core_reg_write(YmzSpuCore *c, uint8_t reg, uint8_t data) {
    if (reg < 0x10u) {
        int ch = ((reg >> 1) & 7) + c->bank * 8;
        if (reg & 1u)
            c->channels[ch].phrase = (uint16_t)((c->channels[ch].phrase & 0xff00u) | data);
        else
            c->channels[ch].phrase = (uint16_t)((c->channels[ch].phrase & 0x00ffu) | ((uint16_t)(data & 7u) << 8));
    } else if (reg < 0x60u) {
        int ch = (reg & 7) + c->bank * 8;
        switch (reg & 0xf8u) {
        case 0x10u: c->channels[ch].volume_target = data; break;
        case 0x18u: c->channels[ch].volume_delay = data; break;
        case 0x20u: c->channels[ch].volume2 = data; break;
        case 0x28u: c->channels[ch].pan = data; break;
        case 0x30u: c->channels[ch].pan_delay = data; break;
        case 0x38u: c->channels[ch].pan1 = data; break;
        case 0x40u: c->channels[ch].pan1_delay = data; break;
        case 0x48u: c->channels[ch].loop = data; break;
        case 0x50u:
            if (data) {
                int phrase = c->channels[ch].phrase;
                c->channels[ch].atbl = (int32_t)((ymz_rom_byte(c, (uint32_t)(4 * phrase)) >> 4) & 7u);
                c->channels[ch].pptr = (int32_t)(8u * ymz_get_phrase_offs(c, phrase));
                c->channels[ch].last_block = 0;
                c->channels[ch].is_playing = 1;
                c->channels[ch].is_paused = 0;
            } else {
                c->channels[ch].is_playing = 0;
            }
            break;
        case 0x58u:
            c->channels[ch].is_paused = data ? 1u : 0u;
            break;
        default: break;
        }
    } else if (reg < 0xd0u) {
        if (c->bank == 0) {
            int sq = reg & 7;
            switch (reg & 0xf8u) {
            case 0x60u:
            case 0x68u:
                sq = (reg >> 1) & 7;
                if (reg & 1u)
                    c->sequences[sq].sequence = (uint16_t)((c->sequences[sq].sequence & 0xff00u) | data);
                else
                    c->sequences[sq].sequence = (uint16_t)((c->sequences[sq].sequence & 0x00ffu) | ((uint16_t)(data & 7u) << 8));
                break;
            case 0x70u:
                if (data) {
                    c->sequences[sq].offset = ymz_get_seq_offs(c, c->sequences[sq].sequence);
                    c->sequences[sq].delay = 0;
                    c->sequences[sq].is_playing = 1;
                    c->sequences[sq].is_paused = 0;
                } else {
                    if (c->sequences[sq].is_playing) {
                        for (int ch = 0; ch < 16; ++ch) {
                            if (c->sequences[sq].stopchan & (1u << ch))
                                c->channels[ch].is_playing = 0;
                        }
                    }
                    c->sequences[sq].is_playing = 0;
                }
                break;
            case 0x78u: c->sequences[sq].is_paused = data ? 1u : 0u; break;
            case 0x80u: c->sequences[sq].loop = data; break;
            case 0x88u:
            case 0x90u:
                sq = (reg - 0x88) >> 1;
                if (reg & 1u)
                    c->sequences[sq].timer = (uint16_t)((c->sequences[sq].timer & 0xff00u) | data);
                else
                    c->sequences[sq].timer = (uint16_t)((c->sequences[sq].timer & 0x00ffu) | ((uint16_t)data << 8));
                break;
            case 0xa0u:
            case 0xa8u:
                sq = (reg >> 1) & 7;
                if (reg & 1u)
                    c->sequences[sq].stopchan = (uint16_t)((c->sequences[sq].stopchan & 0xff00u) | data);
                else
                    c->sequences[sq].stopchan = (uint16_t)((c->sequences[sq].stopchan & 0x00ffu) | ((uint16_t)data << 8));
                break;
            case 0xb0u: c->sqcs[sq].sqc = data; break;
            case 0xb8u:
                if (data) {
                    c->sqcs[sq].offset = ymz774_get_sqc_offs_core(c, c->sqcs[sq].sqc);
                    c->sqcs[sq].is_playing = 1;
                    c->sqcs[sq].is_waiting = 0;
                } else {
                    c->sqcs[sq].is_playing = 0;
                    if (c->sequences[sq].is_playing) {
                        for (int ch = 0; ch < 16; ++ch) {
                            if (c->sequences[sq].stopchan & (1u << ch))
                                c->channels[ch].is_playing = 0;
                        }
                    }
                    c->sequences[sq].is_playing = 0;
                }
                break;
            case 0xc0u: c->sqcs[sq].loop = data; break;
            default: break;
            }
        }
    } else {
        switch (reg) {
        case 0xd0u: c->vlma = data; break;
        case 0xd1u: c->vlma1 = data; break;
        case 0xd2u: c->cpl = data; break;
        case 0xf0u: c->bank = data & 1; break;
        default: break;
        }
    }
}

static inline void ymz_core_reg_write(YmzSpuCore *c, uint8_t reg, uint8_t data) {
    if (c->setup.chip_mode == 0u)
        ymz770_core_reg_write(c, reg, data);
    else
        ymz774_core_reg_write(c, reg, data);
}

YMZ_NOINLINE void ymz770_core_sequencer(YmzSpuCore *c) {
    for (int i = 0; i < 8; ++i) {
        struct YmzSeqCtrl *seq = &c->sequences[i];
        if (!seq->is_playing) continue;
        if (seq->delay > 0) {
            seq->delay--;
        } else {
            uint8_t reg = ymz_rom_byte(c, seq->offset++);
            uint8_t data = ymz_rom_byte(c, seq->offset++);
            switch (reg) {
            case 0x0fu:
                if (seq->loop) {
                    seq->offset = ymz_get_seq_offs(c, seq->sequence);
                } else {
                    for (int ch = 0; ch < 8; ++ch) {
                        if (seq->stopchan & (1u << ch))
                            c->channels[ch].is_playing = 0;
                    }
                    seq->is_playing = 0;
                    seq->delay = 0;
                }
                break;
            case 0x0eu:
                seq->delay += (int32_t)seq->timer * 32 + 32 - 1;
                break;
            default:
                seq->delay = -1;
                ymz770_core_reg_write(c, reg, data);
                break;
            }
        }
    }
}

YMZ_NOINLINE void ymz774_core_sequencer(YmzSpuCore *c) {
    for (int i = 0; i < 16; ++i) {
        struct YmzChCtrl *ch = &c->channels[i];
        if (ch->is_playing && !ch->is_paused && (ch->volume >> 17) != (int32_t)ch->volume_target) {
            if (ch->volume_delay) {
                if ((ch->volume >> 17) < (int32_t)ch->volume_target)
                    ch->volume += (int32_t)c->volinc[ch->volume_delay];
                else
                    ch->volume -= (int32_t)c->volinc[ch->volume_delay];
            } else {
                ch->volume = (int32_t)ch->volume_target << 17;
            }
        }
    }
    for (int i = 0; i < 8; ++i) {
        struct YmzSqcCtrl *sqc = &c->sqcs[i];
        struct YmzSeqCtrl *seq = &c->sequences[i];
        if (sqc->is_playing && !sqc->is_waiting) {
            uint8_t b0 = ymz_rom_byte(c, sqc->offset);
            uint8_t b1 = ymz_rom_byte(c, sqc->offset + 1u);
            seq->sequence = (uint16_t)((((uint16_t)b0 << 8) | b1) & 0x7ffu);
            sqc->offset += 2u;
            seq->loop = ymz_rom_byte(c, sqc->offset++);
            seq->offset = ymz_get_seq_offs(c, seq->sequence);
            seq->delay = 0;
            seq->is_playing = 1;
            seq->is_paused = 0;
            sqc->is_waiting = 1;
            if (ymz_rom_byte(c, sqc->offset++) == 0xffu) {
                if (sqc->loop) {
                    if (sqc->loop != 255u) --sqc->loop;
                    sqc->offset = ymz774_get_sqc_offs_core(c, sqc->sqc);
                } else {
                    sqc->is_playing = 0;
                }
            }
        }
        if (seq->is_playing && !seq->is_paused) {
            if (seq->delay > 0) {
                --seq->delay;
            } else {
                uint8_t reg = ymz_rom_byte(c, seq->offset++);
                uint8_t data = ymz_rom_byte(c, seq->offset++);
                switch (reg) {
                case 0xffu:
                    if (seq->loop) {
                        if (seq->loop != 255u) --seq->loop;
                        seq->offset = ymz_get_seq_offs(c, seq->sequence);
                    } else {
                        for (int ch = 0; ch < 16; ++ch) {
                            if (seq->stopchan & (1u << ch))
                                c->channels[ch].is_playing = 0;
                        }
                        seq->is_playing = 0;
                        sqc->is_waiting = 0;
                    }
                    break;
                case 0xfeu:
                    seq->delay = (int32_t)seq->timer * 32 + 32 - 1;
                    break;
                case 0xf0u:
                    seq->bank = data & 1u;
                    break;
                default: {
                    int32_t temp = c->bank;
                    c->bank = seq->bank;
                    if (c->bank == 0 && reg >= 0x60u && reg < 0xb0u) {
                        int sqn = i;
                        if (reg < 0x70u || (reg >= 0x88u && reg < 0x98u) || reg >= 0xa0u)
                            sqn = i * 2;
                        ymz774_core_reg_write(c, (uint8_t)(reg + sqn), data);
                    } else {
                        ymz774_core_reg_write(c, reg, data);
                    }
                    c->bank = temp;
                    break;
                }
                }
            }
        }
    }
}

static inline int16_t ymz_ch_read_pcm(YmzSpuCore *c, int ch, int32_t ptr) {
    uint32_t base = (uint32_t)ptr & ~YMZ_CH_CACHE_MASK;
    if (__builtin_expect(c->ch_cache_base[ch] != base, 0)) {
        uint32_t ea = ymz_ch_backing_ea(c, ch) + base * 2u;
        ymz_dma_get(c->ch_pcm_cache[ch], ea, YMZ_CH_CACHE_SAMPLES * 2u);
        c->ch_cache_base[ch] = base;
    }
    return c->ch_pcm_cache[ch][(uint32_t)ptr & YMZ_CH_CACHE_MASK];
}

YMZ_NOINLINE int ymz_ch_decode_next(YmzSpuCore *c, int ch) {
    struct YmzChCtrl *chan = &c->channels[ch];
    uint32_t back_ea = ymz_ch_backing_ea(c, ch);
    uint32_t filt_ea = back_ea + (uint32_t)offsetof(struct YmzChBacking, audio_buffer);

    if (c->ch_needs_clear_mask & (1u << ch)) {
        amm_decoder_clear(&c->amm_dec);
        c->ch_needs_clear_mask &= (uint16_t)~(1u << ch);
    } else {
        ymz_dma_get(&c->filter_stage, filt_ea, sizeof(c->filter_stage));
        memcpy(c->amm_dec.audio_buffer, c->filter_stage.audio_buffer, sizeof(c->amm_dec.audio_buffer));
        c->amm_dec.audio_buffer_pos[0] = c->filter_stage.audio_buffer_pos[0];
        c->amm_dec.audio_buffer_pos[1] = c->filter_stage.audio_buffer_pos[1];
    }

    int rem = 0, sr = 0, ch_cnt = 0;
    int ok = amm_decode_buffer(&c->amm_dec, &c->amm_win,
                               &chan->pptr, (int32_t)(c->setup.rom_size * 8u),
                               c->decode_pcm, &rem, &sr, &ch_cnt);
    ++c->decode_calls;

    if (!ok || rem == 0) {
        /* Keep filter state persisted in case of retry/clear */
        memcpy(c->filter_stage.audio_buffer, c->amm_dec.audio_buffer, sizeof(c->amm_dec.audio_buffer));
        c->filter_stage.audio_buffer_pos[0] = c->amm_dec.audio_buffer_pos[0];
        c->filter_stage.audio_buffer_pos[1] = c->amm_dec.audio_buffer_pos[1];
        ymz_dma_put(&c->filter_stage, filt_ea, sizeof(c->filter_stage));
        chan->output_remaining = 0;
        return 0;
    }

    chan->output_remaining = rem;
    /* Persist filter state & decoded PCM back to XDR backing */
    memcpy(c->filter_stage.audio_buffer, c->amm_dec.audio_buffer, sizeof(c->amm_dec.audio_buffer));
    c->filter_stage.audio_buffer_pos[0] = c->amm_dec.audio_buffer_pos[0];
    c->filter_stage.audio_buffer_pos[1] = c->amm_dec.audio_buffer_pos[1];
    ymz_dma_put(&c->filter_stage, filt_ea, sizeof(c->filter_stage));

    uint32_t pcm_bytes = ((uint32_t)(rem * (ch_cnt > 0 ? ch_cnt : 1)) * 2u + 127u) & ~127u;
    if (pcm_bytes > sizeof(c->decode_pcm)) pcm_bytes = sizeof(c->decode_pcm);
    ymz_dma_put(c->decode_pcm, back_ea, pcm_bytes);

    /* Prime this channel's LS mini-cache with the first 256 samples directly (saves 1 DMA) */
    memcpy(c->ch_pcm_cache[ch], c->decode_pcm, YMZ_CH_CACHE_SAMPLES * 2u);
    c->ch_cache_base[ch] = 0u;
    return 1;
}

YMZ_NOINLINE void ymz_core_generate(YmzSpuCore *c, int32_t samples) {
    if (samples <= 0) return;
    if (c->src_pos + samples > (int32_t)YMZ_SRC_BUF_MAX) {
        samples = (int32_t)YMZ_SRC_BUF_MAX - c->src_pos;
        if (samples <= 0) return;
    }
    int16_t *outL = c->src_buf_l + 1 + c->src_pos;
    int16_t *outR = c->src_buf_r + 1 + c->src_pos;
    const int n_ch = (c->setup.chip_mode == 0u) ? 8 : 16;

    for (int32_t i = 0; i < samples; ++i) {
        if (c->setup.chip_mode == 0u)
            ymz770_core_sequencer(c);
        else
            ymz774_core_sequencer(c);

        int32_t mixl = 0, mixr = 0;
        for (int ch = 0; ch < n_ch; ++ch) {
            struct YmzChCtrl *chan = &c->channels[ch];
            if (chan->output_remaining > 0) {
                int16_t raw = ymz_ch_read_pcm(c, ch, chan->output_ptr++);
                int32_t smpl = ((int32_t)raw * (chan->volume >> 17)) >> 7;
                smpl = (smpl * (int32_t)chan->volume2) >> 7;
                mixr += (smpl * (int32_t)chan->pan) >> 7;
                mixl += (smpl * (128 - (int32_t)chan->pan)) >> 7;
                chan->output_remaining--;
                if (chan->output_remaining == 0 && !chan->is_playing) {
                    c->ch_needs_clear_mask |= (uint16_t)(1u << ch);
                }
            }
            if (chan->output_remaining == 0 && chan->is_playing && !chan->is_paused) {
retry:
                if (chan->last_block) {
                    if (chan->loop) {
                        if (chan->loop != 255u) --chan->loop;
                        int phrase = chan->phrase;
                        chan->atbl = (int32_t)((ymz_rom_byte(c, (uint32_t)(4 * phrase)) >> 4) & 7u);
                        chan->pptr = (int32_t)(8u * ymz_get_phrase_offs(c, phrase));
                    } else {
                        chan->is_playing = 0;
                        chan->output_remaining = 0;
                        c->ch_needs_clear_mask |= (uint16_t)(1u << ch);
                    }
                }
                if (chan->is_playing) {
                    if (!ymz_ch_decode_next(c, ch)) {
                        chan->is_playing = !chan->last_block;
                        chan->last_block = 1;
                        chan->output_remaining = 0;
                        goto retry;
                    }
                    chan->last_block = (chan->output_remaining < 1152) ? 1u : 0u;
                    chan->output_ptr = 0;
                }
            }
        }

        mixr *= (int32_t)c->vlma;
        mixl *= (int32_t)c->vlma;
        mixr >>= (7 - (int)c->bsl);
        mixl >>= (7 - (int)c->bsl);

        const int32_t ClipMax3 = 32768 * 75 / 100;
        const int32_t ClipMax2 = 32768 * 875 / 1000;
        switch (c->cpl) {
        case 3:
            mixl = (mixl > ClipMax3) ? ClipMax3 : (mixl < -ClipMax3) ? -ClipMax3 : mixl;
            mixr = (mixr > ClipMax3) ? ClipMax3 : (mixr < -ClipMax3) ? -ClipMax3 : mixr;
            break;
        case 2:
            mixl = (mixl > ClipMax2) ? ClipMax2 : (mixl < -ClipMax2) ? -ClipMax2 : mixl;
            mixr = (mixr > ClipMax2) ? ClipMax2 : (mixr < -ClipMax2) ? -ClipMax2 : mixr;
            break;
        case 1:
            mixl = ymz_clip16(mixl);
            mixr = ymz_clip16(mixr);
            break;
        default:
            break;
        }
        if (c->mute) {
            mixl = 0;
            mixr = 0;
        }
        outL[i] = (int16_t)mixl;
        outR[i] = (int16_t)mixr;
    }
    c->src_pos += samples;
}

YMZ_NOINLINE void ymz_core_drain_log(YmzSpuCore *c, uint32_t write_head) {
    while (c->write_tail != write_head) {
        uint32_t idx = c->write_tail & YMZ_LOG_MASK;
        uint32_t avail = write_head - c->write_tail;
        uint32_t contig = YMZ_LOG_CAP - idx;
        if (avail > contig) avail = contig;
        if (avail > 64u) avail = 64u;

        /* Align DMA fetch to 128B (16 entries) */
        uint32_t aligned_idx = idx & ~15u;
        uint32_t end_idx = (idx + avail + 15u) & ~15u;
        if (end_idx > YMZ_LOG_CAP) end_idx = YMZ_LOG_CAP;
        uint32_t fetch_cnt = end_idx - aligned_idx;
        if (fetch_cnt > 64u) {
            fetch_cnt = 64u;
            avail = aligned_idx + fetch_cnt - idx;
        }
        ymz_dma_get(c->log_batch, c->setup.log_ea + aligned_idx * (uint32_t)sizeof(struct YmzLogEntry),
                    fetch_cnt * (uint32_t)sizeof(struct YmzLogEntry));

        uint32_t start_off = idx - aligned_idx;
        for (uint32_t k = 0; k < avail; ++k) {
            const struct YmzLogEntry *e = &c->log_batch[start_off + k];
            if ((e->flags & YMZ_LOG_FLAG_SYNC_BEFORE) && (int32_t)e->src_pos > c->src_pos) {
                ymz_core_generate(c, (int32_t)e->src_pos - c->src_pos);
            }
            ymz_core_reg_write(c, e->reg, e->data);
        }
        c->write_tail += avail;
    }
}

/* Exact match with FBNeo Stream::render() (samplesample / upsample / downsample + carry-over) */
YMZ_NOINLINE void ymz_core_render_frame(YmzSpuCore *c, uint32_t framelen, uint32_t out_samples,
                                         uint32_t volume_q16, uint32_t pcm_slot) {
    if (out_samples > YMZ_PCM_SLOT_MAX_FRAMES) out_samples = YMZ_PCM_SLOT_MAX_FRAMES;
    if (framelen > YMZ_SRC_BUF_MAX) framelen = YMZ_SRC_BUF_MAX;

    if ((int32_t)framelen > c->src_pos) {
        ymz_core_generate(c, (int32_t)framelen - c->src_pos);
    }

    const int16_t *inL = c->src_buf_l + 1;
    const int16_t *inR = c->src_buf_r + 1;
    const float vol_f = (float)volume_q16 * (1.0f / 65536.0f);
    const uint32_t rate_from = c->setup.sample_rate_from;
    const uint32_t rate_to = c->setup.sample_rate_to ? c->setup.sample_rate_to : 44100u;

    uint32_t nonzero = 0;
    int16_t *dst = c->pcm_out;

    if (rate_from == rate_to) {
        for (uint32_t i = 0; i < out_samples; ++i, dst += 2, c->frac_pos += c->sample_size) {
            int32_t sp = (int32_t)(c->frac_pos >> 16);
            int32_t sl = ymz_clip16((int32_t)((float)inL[sp] * vol_f));
            int32_t sr = ymz_clip16((int32_t)((float)inR[sp] * vol_f));
            dst[0] = (int16_t)sl;
            dst[1] = (int16_t)sr;
            nonzero += (sl != 0) + (sr != 0);
        }
    } else if (rate_from < rate_to) {
        /* Exact parity with stream.h:257-293 upsample() */
        for (uint32_t i = 0; i < out_samples; ++i, dst += 2, c->frac_pos += c->sample_size) {
            int32_t sp = (int32_t)(c->frac_pos >> 16);
            int32_t frac = (int32_t)((c->frac_pos >> 4) & 0x0fffu);
            int32_t sl = (int32_t)inL[sp - 1] + ((((int32_t)inL[sp] - (int32_t)inL[sp - 1]) * frac) >> 16);
            int32_t sr = (int32_t)inR[sp - 1] + ((((int32_t)inR[sp] - (int32_t)inR[sp - 1]) * frac) >> 16);
            sl = ymz_clip16((int32_t)((float)sl * vol_f));
            sr = ymz_clip16((int32_t)((float)sr * vol_f));
            dst[0] = (int16_t)sl;
            dst[1] = (int16_t)sr;
            nonzero += (sl != 0) + (sr != 0);
        }
    } else {
        /* Exact parity with stream.h:159-255 downsample() */
        for (uint32_t i = 0; i < out_samples; ++i, dst += 2, c->frac_pos += c->sample_size) {
            int32_t sp = (int32_t)(c->frac_pos >> 16) - 1;
            int32_t samples_sourced = 0;
            int32_t left = (int32_t)c->sample_size;
            int32_t pvol = (int32_t)((1u << 16) - (uint32_t)(c->frac_pos & 0xffffu));
            int64_t accL = ((int64_t)inL[sp] * pvol) >> 8;
            int64_t accR = ((int64_t)inR[sp] * pvol) >> 8;
            ++sp;
            samples_sourced += pvol >> 8;
            left -= pvol;
            while (left >= (1 << 16)) {
                accL += (int64_t)inL[sp] << 8;
                accR += (int64_t)inR[sp] << 8;
                ++sp;
                samples_sourced += (1 << 8);
                left -= (1 << 16);
            }
            if (sp < (int32_t)framelen) {
                pvol = (left & 0xffff) >> 8;
                accL += (int64_t)inL[sp] * pvol;
                accR += (int64_t)inR[sp] * pvol;
                samples_sourced += pvol;
            }
            int32_t sl = samples_sourced ? (int32_t)(accL / samples_sourced) : 0;
            int32_t sr = samples_sourced ? (int32_t)(accR / samples_sourced) : 0;
            sl = ymz_clip16((int32_t)((float)sl * vol_f));
            sr = ymz_clip16((int32_t)((float)sr * vol_f));
            dst[0] = (int16_t)sl;
            dst[1] = (int16_t)sr;
            nonzero += (sl != 0) + (sr != 0);
        }
    }

    c->nonzero_samples = nonzero;

    /* Carry-over shift matching stream.h:104-117 */
    int32_t whole = (int32_t)(c->frac_pos >> 16);
    int32_t new_pos = (int32_t)framelen - whole;
    if (new_pos < 0) new_pos = 0;
    if (new_pos > 3) new_pos = 3;
    int16_t *wL = c->src_buf_l + 1;
    int16_t *wR = c->src_buf_r + 1;
    for (int32_t i = -1; i < new_pos; ++i) {
        wL[i] = wL[i + whole];
        wR[i] = wR[i + whole];
    }
    c->src_pos = new_pos;
    c->frac_pos &= 0xffffu;

    /* DMA rendered PCM slot to XDR ring */
    uint32_t slot_ea = c->setup.pcm_ring_ea + (pcm_slot & YMZ_PCM_SLOT_MASK) * (uint32_t)sizeof(struct YmzPcmSlot);
    uint32_t bytes = (out_samples * 4u + 127u) & ~127u;
    if (bytes > sizeof(struct YmzPcmSlot)) bytes = sizeof(struct YmzPcmSlot);
    if (bytes) ymz_dma_put(c->pcm_out, slot_ea, bytes);
}

YMZ_NOINLINE void ymz_core_save_state(YmzSpuCore *c) {
    /* Flush any deferred channel filter clears into XDR backing */
    if (c->ch_needs_clear_mask) {
        memset(&c->filter_stage, 0, sizeof(c->filter_stage));
        c->filter_stage.audio_buffer_pos[0] = 16 * 32;
        c->filter_stage.audio_buffer_pos[1] = 16 * 32;
        for (int ch = 0; ch < 16; ++ch) {
            if (c->ch_needs_clear_mask & (1u << ch)) {
                uint32_t filt_ea = ymz_ch_backing_ea(c, ch) + (uint32_t)offsetof(struct YmzChBacking, audio_buffer);
                ymz_dma_put(&c->filter_stage, filt_ea, sizeof(c->filter_stage));
            }
        }
        c->ch_needs_clear_mask = 0;
    }

    memset(&c->state_stage, 0, sizeof(c->state_stage));
    c->state_stage.cur_reg = c->cur_reg;
    c->state_stage.mute = c->mute;
    c->state_stage.doen = c->doen;
    c->state_stage.vlma = c->vlma;
    c->state_stage.vlma1 = c->vlma1;
    c->state_stage.bsl = c->bsl;
    c->state_stage.cpl = c->cpl;
    c->state_stage.bank = c->bank;
    c->state_stage.resampler_frac = (uint32_t)(c->frac_pos & 0xffffu);
    c->state_stage.carry_pos = c->src_pos;
    for (int i = 0; i < 4; ++i) {
        c->state_stage.carry_l[i] = c->src_buf_l[i];
        c->state_stage.carry_r[i] = c->src_buf_r[i];
    }
    memcpy(c->state_stage.channels, c->channels, sizeof(c->channels));
    memcpy(c->state_stage.sequences, c->sequences, sizeof(c->sequences));
    memcpy(c->state_stage.sqcs, c->sqcs, sizeof(c->sqcs));
    ymz_dma_put(&c->state_stage, c->setup.state_blob_ea, sizeof(c->state_stage));
}

YMZ_NOINLINE void ymz_core_load_state(YmzSpuCore *c) {
    ymz_dma_get(&c->state_stage, c->setup.state_blob_ea, sizeof(c->state_stage));
    c->cur_reg = c->state_stage.cur_reg;
    c->mute = c->state_stage.mute;
    c->doen = c->state_stage.doen;
    c->vlma = c->state_stage.vlma;
    c->vlma1 = c->state_stage.vlma1;
    c->bsl = c->state_stage.bsl;
    c->cpl = c->state_stage.cpl;
    c->bank = c->state_stage.bank;
    c->frac_pos = c->state_stage.resampler_frac & 0xffffu;
    c->src_pos = c->state_stage.carry_pos;
    if (c->src_pos < 0 || c->src_pos > 3) c->src_pos = 0;
    for (int i = 0; i < 4; ++i) {
        c->src_buf_l[i] = c->state_stage.carry_l[i];
        c->src_buf_r[i] = c->state_stage.carry_r[i];
    }
    memcpy(c->channels, c->state_stage.channels, sizeof(c->channels));
    memcpy(c->sequences, c->state_stage.sequences, sizeof(c->sequences));
    memcpy(c->sqcs, c->state_stage.sqcs, sizeof(c->sqcs));
    c->ch_needs_clear_mask = 0;
    for (int i = 0; i < 16; ++i) c->ch_cache_base[i] = 0xffffffffu;
    c->write_tail = 0;
}

YMZ_NOINLINE uint32_t ymz_core_execute_cmd(YmzSpuCore *c, const struct YmzSpuBell *bell, struct YmzSpuEcho *echo) {
    if (bell->magic != YMZ_SPU_MAGIC) return 1u;
    c->decode_calls = 0;
    c->nonzero_samples = 0;

    switch (bell->cmd) {
    case YMZ_CMD_NOP:
        break;
    case YMZ_CMD_STEP:
        ymz_core_drain_log(c, bell->write_head);
        if ((int32_t)bell->target_src_pos > c->src_pos)
            ymz_core_generate(c, (int32_t)bell->target_src_pos - c->src_pos);
        break;
    case YMZ_CMD_RENDER_FRAME:
        ymz_core_drain_log(c, bell->write_head);
        ymz_core_render_frame(c, bell->framelen, bell->out_samples, bell->volume_q16, bell->pcm_slot);
        echo->pcm_ready_slot = bell->pcm_slot & YMZ_PCM_SLOT_MASK;
        echo->pcm_ready_frame_id = bell->frame_id;
        echo->pcm_samples_written = bell->out_samples;
        break;
    case YMZ_CMD_SYNC_READ:
        ymz_core_drain_log(c, bell->write_head);
        if ((int32_t)bell->target_src_pos > c->src_pos)
            ymz_core_generate(c, (int32_t)bell->target_src_pos - c->src_pos);
        break;
    case YMZ_CMD_RESET:
        ymz_core_reset(c);
        c->write_tail = bell->write_head;
        break;
    case YMZ_CMD_LOAD_STATE:
        ymz_core_load_state(c);
        c->write_tail = bell->write_head;
        break;
    case YMZ_CMD_SAVE_STATE:
        ymz_core_drain_log(c, bell->write_head);
        if ((int32_t)bell->target_src_pos > c->src_pos)
            ymz_core_generate(c, (int32_t)bell->target_src_pos - c->src_pos);
        ymz_core_save_state(c);
        break;
    default:
        return 2u;
    }

    echo->write_tail = c->write_tail;
    echo->cur_src_pos = (uint32_t)c->src_pos;
    echo->playing_mask = ymz_core_playing_mask(c);
    echo->decode_calls = c->decode_calls;
    echo->nonzero_samples = c->nonzero_samples;
    return 0u;
}

#ifdef __cplusplus
}
#endif

#endif /* FBNEO_SND_SPU_YMZ770_SPU_CORE_H */
