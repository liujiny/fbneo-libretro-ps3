/* Shared 128B-aligned PPU <-> SPU protocol for YMZ770C / YMZ774 audio offload (5th SPU).
 * Pure C99: no host pointers or SDK types; all main-memory addresses are 32-bit EAs.
 */
#ifndef FBNEO_SND_SPU_YMZ770_SPU_PROTOCOL_H
#define FBNEO_SND_SPU_YMZ770_SPU_PROTOCOL_H

#include <stdint.h>

#define YMZ_SPU_MAGIC           0x594D5A35u /* "YMZ5" */

/* Register write log ring: 512 entries x 8B = 4 KiB (32 cache lines) */
#define YMZ_LOG_CAP             512u
#define YMZ_LOG_MASK            (YMZ_LOG_CAP - 1u)

/* Output PCM ring: 4 slots x 1024 stereo frames x 4B = 16 KiB (each slot 4 KiB) */
#define YMZ_PCM_SLOTS           4u
#define YMZ_PCM_SLOT_MASK       (YMZ_PCM_SLOTS - 1u)
#define YMZ_PCM_SLOT_MAX_FRAMES 1024u

/* Maximum source samples per frame (44100 / 50 + margin) */
#define YMZ_SRC_BUF_MAX         1024u

/* Commands carried in YmzSpuBell::cmd */
enum {
    YMZ_CMD_NOP          = 0u,
    YMZ_CMD_STEP         = 1u, /* Consume write log & advance source samples to target_src_pos */
    YMZ_CMD_RENDER_FRAME = 2u, /* Consume log, advance to framelen, resample to pcm_slot */
    YMZ_CMD_SYNC_READ    = 3u, /* Advance to target_src_pos & publish echo.playing_mask */
    YMZ_CMD_RESET        = 4u, /* Match ymz770_reset() */
    YMZ_CMD_LOAD_STATE   = 5u, /* Load chip + channel state from state_blob_ea + ch_backing_ea */
    YMZ_CMD_SAVE_STATE   = 6u, /* Flush log & write chip + channel state to state_blob_ea + ch_backing_ea */
    YMZ_CMD_QUIT         = 7u  /* Graceful SPU thread exit */
};

/* SPU lifecycle states reported in YmzSpuEcho::state */
enum {
    YMZ_SPU_INIT    = 0u,
    YMZ_SPU_RUNNING = 1u,
    YMZ_SPU_EXITED  = 2u
};

/* YmzLogEntry::flags */
#define YMZ_LOG_FLAG_SYNC_BEFORE 1u

/* YmzSpuBell::flags */
#define YMZ_BELL_FLAG_ADD_STREAM 1u

/* 1. One-shot initialization setup (128B, passed via SPU main arg3) */
struct YmzSpuSetup {
    uint32_t magic;
    uint32_t chip_mode;        /* 0 = YMZ770C (16kHz), 1 = YMZ774 (44.1kHz) */
    uint32_t sample_rate_from; /* 16000 or 44100 */
    uint32_t sample_rate_to;   /* nBurnSoundRate (e.g. 44100) */
    uint32_t rom_ea;           /* m_rom base EA (arbitrary alignment supported) */
    uint32_t rom_size;         /* m_rom_size */
    uint32_t rom_mask;         /* m_rom_mask */
    uint32_t log_ea;           /* YmzWriteLog EA */
    uint32_t pcm_ring_ea;      /* YmzPcmRing EA */
    uint32_t ch_backing_ea;    /* YmzChBacking[16] EA */
    uint32_t state_blob_ea;    /* YmzSpuStateBlob EA */
    uint32_t pad[21];
} __attribute__((aligned(128)));

/* 2. PPU -> SPU dedicated 128B lock-line doorbell (never memset while live; write seq last after lwsync) */
struct YmzSpuBell {
    uint32_t magic;
    uint32_t cmd;
    uint32_t write_head;       /* Monotonic producer cursor (index = write_head & YMZ_LOG_MASK) */
    uint32_t target_src_pos;   /* Target source sample position within current frame */
    uint32_t framelen;         /* Total source samples for this frame (samples_to_source(out_samples)) */
    uint32_t out_samples;      /* Host stereo frames requested (nBurnSoundLen) */
    uint32_t pcm_slot;         /* Target PCM ring slot [0..3] */
    uint32_t volume_q16;       /* (uint32_t)(stream.volume * 65536.0 + 0.5) */
    uint32_t flags;            /* YMZ_BELL_FLAG_* */
    uint32_t frame_id;         /* Monotonic video frame id */
    volatile uint32_t quit;    /* 1 = exit */
    volatile uint32_t seq;     /* Monotonic non-zero sequence; written last to trigger LLR_LOST */
    uint32_t pad[20];
} __attribute__((aligned(128)));

/* 3. SPU -> PPU dedicated 128B echo line (isolated from YmzSpuBell) */
struct YmzSpuEcho {
    volatile uint32_t state;      /* YMZ_SPU_* */
    volatile uint32_t seq;        /* Echoed bell.seq */
    uint32_t status;              /* 0 = OK, non-zero = error code */
    uint32_t write_tail;          /* Monotonic consumer cursor */
    uint32_t cur_src_pos;         /* Current source sample position inside frame */
    uint32_t pcm_ready_slot;      /* Last rendered PCM slot */
    uint32_t pcm_ready_frame_id;  /* Last rendered frame_id */
    uint32_t pcm_samples_written; /* Stereo frames written into pcm_ready_slot */
    uint32_t playing_mask;        /* bit0..15: channels[0..15].is_playing; bit16..23: sequences[0..7].is_playing */
    uint32_t decode_calls;        /* AMM decode calls during this command */
    uint32_t spu_ticks;           /* SPU decrementer ticks for this command */
    uint32_t nonzero_samples;     /* Non-zero int16 samples in rendered PCM slot */
    uint32_t pad[20];
} __attribute__((aligned(128)));

/* 4. Register write log entry (8B) and 4 KiB ring */
struct YmzLogEntry {
    uint32_t src_pos; /* Frame-relative source sample timestamp */
    uint8_t  reg;     /* Latched m_cur_reg */
    uint8_t  data;    /* Register data byte */
    uint8_t  flags;   /* YMZ_LOG_FLAG_* */
    uint8_t  pad;
};

struct YmzWriteLog {
    struct YmzLogEntry entries[YMZ_LOG_CAP];
} __attribute__((aligned(128)));

/* 5. Output stereo PCM ring: 4 slots x 4096B = 16 KiB */
struct YmzPcmSlot {
    int16_t lr[YMZ_PCM_SLOT_MAX_FRAMES * 2];
} __attribute__((aligned(128)));

struct YmzPcmRing {
    struct YmzPcmSlot slots[YMZ_PCM_SLOTS];
} __attribute__((aligned(128)));

/* 6. Per-channel XDR backing store (16,512 B = 8,192 B PCM + 8,320 B AMM filter state).
 * Split into two <=16 KiB 128B-aligned DMA halves so each fits a single MFC transfer. */
struct YmzChBacking {
    int16_t  output_data[0x1000];      /* offset 0,     8,192 B */
    float    audio_buffer[2][32 * 32]; /* offset 8192,  8,192 B */
    int32_t  audio_buffer_pos[2];      /* offset 16384,     8 B */
    uint32_t pad[30];                  /* offset 16392,   120 B -> total 16,512 B */
} __attribute__((aligned(128)));

/* 7. Save/load state control block (2,048 B) */
struct YmzChCtrl {
    uint16_t phrase;
    uint16_t pad0;
    uint8_t  pan, pan_delay, pan1, pan1_delay;
    uint8_t  volume_target, volume_delay, volume2, loop;
    uint8_t  is_playing, last_block, is_paused, pad1;
    int32_t  volume;
    int32_t  output_remaining, output_ptr, atbl, pptr;
}; /* 36 B */

struct YmzSeqCtrl {
    int32_t  delay;
    uint32_t offset;
    uint16_t sequence, timer, stopchan;
    uint8_t  loop, bank, is_playing, is_paused;
    uint8_t  pad[2];
}; /* 20 B */

struct YmzSqcCtrl {
    uint32_t offset;
    uint8_t  sqc, loop, is_playing, is_waiting;
}; /* 8 B */

struct YmzSpuStateBlob {
    uint8_t  cur_reg, mute, doen, vlma, vlma1, bsl, cpl, pad0;
    int32_t  bank;
    uint32_t resampler_frac;   /* Stream::nFractionalPosition & 0xffff */
    int32_t  carry_pos;        /* Stream::nPosition (carry-over samples from previous frame) */
    int16_t  carry_l[4];       /* in_buffer[0][-1 .. 2] */
    int16_t  carry_r[4];       /* in_buffer[1][-1 .. 2] */
    struct YmzChCtrl  channels[16];  /* 576 B */
    struct YmzSeqCtrl sequences[8];  /* 160 B */
    struct YmzSqcCtrl sqcs[8];       /* 64 B */
    uint8_t  pad2[1212];             /* Pad to 2048 B */
} __attribute__((aligned(128)));

typedef char ymz_chk_setup[sizeof(struct YmzSpuSetup) == 128 ? 1 : -1];
typedef char ymz_chk_bell[sizeof(struct YmzSpuBell) == 128 ? 1 : -1];
typedef char ymz_chk_echo[sizeof(struct YmzSpuEcho) == 128 ? 1 : -1];
typedef char ymz_chk_logent[sizeof(struct YmzLogEntry) == 8 ? 1 : -1];
typedef char ymz_chk_log[sizeof(struct YmzWriteLog) == 4096 ? 1 : -1];
typedef char ymz_chk_slot[sizeof(struct YmzPcmSlot) == 4096 ? 1 : -1];
typedef char ymz_chk_back[sizeof(struct YmzChBacking) == 16512 ? 1 : -1];
typedef char ymz_chk_chctrl[sizeof(struct YmzChCtrl) == 36 ? 1 : -1];
typedef char ymz_chk_seqctrl[sizeof(struct YmzSeqCtrl) == 20 ? 1 : -1];
typedef char ymz_chk_sqcctrl[sizeof(struct YmzSqcCtrl) == 8 ? 1 : -1];
typedef char ymz_chk_blob[sizeof(struct YmzSpuStateBlob) == 2048 ? 1 : -1];

#endif /* FBNEO_SND_SPU_YMZ770_SPU_PROTOCOL_H */
