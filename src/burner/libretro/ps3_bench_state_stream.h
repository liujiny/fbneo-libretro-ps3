// Private benchmark and interactive checkpoints: stream scan areas without a second RAM/VRAM copy.
// Same-endian, same core version/layout only. No second state-sized allocation; stdio may allocate its small internal buffer.
#ifndef PS3_BENCH_STATE_STREAM_H
#define PS3_BENCH_STATE_STREAM_H

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "libretro.h"

extern "C" retro_environment_t environ_cb;

#ifdef __PS3__
static inline void ps3_savestate_osd(const char *msg, unsigned duration_frames)
{
    if (environ_cb) {
        struct retro_message m;
        m.msg = msg;
        m.frames = duration_frames;
        environ_cb(RETRO_ENVIRONMENT_SET_MESSAGE, &m);
    }
}
#endif

static inline void ps3_ensure_parent_dirs(const char *path)
{
    char tmp[512];
    strncpy(tmp, path, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0777);
            *p = '/';
        }
    }
}

struct Ps3BenchStateHeader {
    char magic[8];
    UINT32 version;
    char game[32];
    UINT32 frame, areas, bytes, checksum;
};
struct Ps3BenchStateIO {
    FILE *f;
    int mode, ok, skip_slabs; // 0=save, 1=validate, 2=load
    UINT32 areas, bytes, checksum;
};
static Ps3BenchStateIO ps3_state_io;

static UINT32 ps3_state_hash(UINT32 hash, const void *ptr, size_t len)
{
    const unsigned char *p = (const unsigned char *)ptr;
    while (len--) hash = (hash ^ *p++) * 16777619u;
    return hash;
}
static bool ps3_state_file_transfer(FILE *f, void *data, size_t len, bool writing)
{
    if (len == 0) return true;
    if (writing) {
        return fwrite(data, 1, len, f) == len;
    } else {
        return fread(data, 1, len, f) == len;
    }
}
static bool ps3_state_exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}
static INT32 __cdecl ps3_state_area(BurnArea *area)
{
    if (!ps3_state_io.ok) return 1;

    // Legacy STA2 omitted persistent VRAM. Only that format retains the old reset behavior.
    if (ps3_state_io.skip_slabs && area->szName && strcmp(area->szName, "epic12 slab") == 0) {
        if (ps3_state_io.mode == 2) {
            memset(area->Data, 0, area->nLen);
        }
        return 0;
    }

    UINT32 expected[2] = { area->nLen, 2166136261u };
    if (area->szName)
        expected[1] = ps3_state_hash(expected[1], area->szName, strlen(area->szName));
    UINT32 record[2];
    memcpy(record, expected, sizeof(record));
    bool writing = ps3_state_io.mode == 0;
    if (!ps3_state_file_transfer(ps3_state_io.f, record, sizeof(record), writing) ||
        memcmp(record, expected, sizeof(record))) {
        ps3_state_io.ok = 0; return 1;
    }
    ps3_state_io.checksum = ps3_state_hash(ps3_state_io.checksum, record, sizeof(record));

    if (ps3_state_io.mode == 1) {
        char chunk[4096];
        UINT32 remaining = area->nLen;
        while (remaining) {
            size_t size = remaining < sizeof(chunk) ? remaining : sizeof(chunk);
            if (!ps3_state_file_transfer(ps3_state_io.f, chunk, size, false)) {
                ps3_state_io.ok = 0; return 1;
            }
            ps3_state_io.checksum = ps3_state_hash(ps3_state_io.checksum, chunk, size);
            remaining -= size;
        }
    } else {
        // If large area (>= 1MB, e.g. All RAM 16.8MB), transfer in 4MB slices with visual progress
        if (area->nLen >= 1024 * 1024) {
            const size_t total = area->nLen;
            const size_t slice_size = 4 * 1024 * 1024;
            size_t done = 0;
            char *p = (char *)area->Data;
            while (done < total) {
                size_t chunk = (total - done) < slice_size ? (total - done) : slice_size;
                if (!ps3_state_file_transfer(ps3_state_io.f, p + done, chunk, writing)) {
                    ps3_state_io.ok = 0; return 1;
                }
                done += chunk;
#ifdef __PS3__
                if (ps3_state_io.skip_slabs) {
                    int pct = (int)((done * 90) / total);
                    char pmsg[64];
                    snprintf(pmsg, sizeof(pmsg), "%s state... [%2d%%]", writing ? "Saving" : "Loading", pct);
                    ps3_savestate_osd(pmsg, 60);
                }
#endif
            }
            ps3_state_io.checksum = ps3_state_hash(ps3_state_io.checksum, area->Data, area->nLen);
        } else {
            if (!ps3_state_file_transfer(ps3_state_io.f, area->Data, area->nLen, writing)) {
                ps3_state_io.ok = 0; return 1;
            }
            ps3_state_io.checksum = ps3_state_hash(ps3_state_io.checksum, area->Data, area->nLen);
        }
    }
    ++ps3_state_io.areas;
    ps3_state_io.bytes += area->nLen;
    return 0;
}
static bool ps3_state_scan(FILE *f, int mode, const Ps3BenchStateHeader *expected, int skip_slabs)
{
    INT32 (__cdecl *previous)(BurnArea *) = BurnAcb;
    memset(&ps3_state_io, 0, sizeof(ps3_state_io));
    ps3_state_io.f = f; ps3_state_io.mode = mode; ps3_state_io.ok = 1;
    ps3_state_io.skip_slabs = skip_slabs;
    ps3_state_io.checksum = 2166136261u;
    BurnAcb = ps3_state_area;
    BurnAreaScan(ACB_FULLSCAN | (mode == 2 ? ACB_WRITE : ACB_READ), NULL);
    BurnAcb = previous;
    return ps3_state_io.ok && (!expected ||
        (ps3_state_io.areas == expected->areas && ps3_state_io.bytes == expected->bytes &&
         ps3_state_io.checksum == expected->checksum));
}
static bool ps3_bench_stream_save(const char *path)
{
    ps3_ensure_parent_dirs(path);
    char temporary[512];
    if (strlen(path) + 6 >= sizeof(temporary)) return false;
    snprintf(temporary, sizeof(temporary), "%s.part", path);
    FILE *f = fopen(temporary, "wb");
    if (!f) return false;

    bool is_bench = (strstr(path, "fbneo_bench_state.bin") != NULL);
    int skip_slabs = 0; // EPIC12 VRAM is persistent, including interactive saves.

#ifdef __PS3__
    if (!is_bench) {
        ps3_savestate_osd("Saving state... [  0%]", 60);
    }
#endif

    Ps3BenchStateHeader h;
    memset(&h, 0, sizeof(h));
    memcpy(h.magic, "CV1KSTA3", 8);
    h.version = nBurnVer; h.frame = nCurrentFrame;
    strncpy(h.game, BurnDrvGetTextA(DRV_NAME), sizeof(h.game) - 1);
    bool ok = ps3_state_file_transfer(f, &h, sizeof(h), true) && ps3_state_scan(f, 0, NULL, skip_slabs);
    if (ok) {
        h.areas = ps3_state_io.areas; h.bytes = ps3_state_io.bytes;
        h.checksum = ps3_state_io.checksum;
        ok = (fseek(f, 0, SEEK_SET) == 0) && ps3_state_file_transfer(f, &h, sizeof(h), true);
    }
    if (fclose(f) != 0) ok = false;
    if (ok) {
        if (rename(temporary, path) != 0) {
            char backup[560];
            bool moved = false;
            if (ps3_state_exists(path)) {
                for (unsigned serial = 0; serial < 100; ++serial) {
                    snprintf(backup, sizeof(backup), "%s.previous.%u.%u", path, h.frame, serial);
                    if (!ps3_state_exists(backup)) {
                        moved = rename(path, backup) == 0;
                        break;
                    }
                }
            }
            ok = moved && rename(temporary, path) == 0;
            if (moved && !ok) rename(backup, path);
        }
    }
    if (!ok) remove(temporary);
#ifdef __PS3__
    if (!is_bench) {
        const char *base = strrchr(path, '/');
        base = base ? base + 1 : path;
        char res_msg[128];
        if (ok) {
            snprintf(res_msg, sizeof(res_msg), "State saved: %s (frame %u, %u MB)", base, h.frame,
                     (unsigned)((sizeof(h) + (unsigned long long)h.bytes + 8ULL*h.areas + (1<<19)) >> 20));
            ps3_savestate_osd(res_msg, 180);
        } else {
            snprintf(res_msg, sizeof(res_msg), "Failed to save %s!", base);
            ps3_savestate_osd(res_msg, 180);
        }
    }
#endif
    return ok;
}
static bool ps3_bench_stream_load(const char *path)
{
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;

    bool is_bench = (strstr(path, "fbneo_bench_state.bin") != NULL);

    FILE *f = fopen(path, "rb");
    if (!f) {
#ifdef __PS3__
        if (!is_bench) {
            char err_msg[128];
            snprintf(err_msg, sizeof(err_msg), "Load failed: %s not found!", base);
            ps3_savestate_osd(err_msg, 180);
        }
#endif
        return false;
    }

#ifdef __PS3__
    if (!is_bench) {
        ps3_savestate_osd("Loading state... [  0%]", 60);
    }
#endif

    Ps3BenchStateHeader h;
    bool ok = ps3_state_file_transfer(f, &h, sizeof(h), false) &&
        (!memcmp(h.magic, "CV1KBST1", 8) || !memcmp(h.magic, "CV1KSTA2", 8) || !memcmp(h.magic, "CV1KSTA3", 8)) &&
        h.version == (UINT32)nBurnVer &&
        !strncmp(h.game, BurnDrvGetTextA(DRV_NAME), sizeof(h.game));

    if (!ok) {
        fclose(f);
#ifdef __PS3__
        if (!is_bench) {
            char err_msg[128];
            snprintf(err_msg, sizeof(err_msg), "Load failed: %s incompatible!", base);
            ps3_savestate_osd(err_msg, 180);
        }
#endif
        return false;
    }

    bool is_sta2 = !memcmp(h.magic, "CV1KSTA2", 8);
    int skip_slabs = is_sta2 ? 1 : 0;

    // Check the complete length before mutating RAM, then restore once.
    // Checksum failure during a single-pass load may leave partially restored state.
    long expected_size = (long)(sizeof(h) + (unsigned long long)h.bytes + (unsigned long long)h.areas * 8);
    ok = fseek(f, 0, SEEK_END) == 0 && ftell(f) == expected_size &&
         fseek(f, sizeof(h), SEEK_SET) == 0;
    if (ok) ok = ps3_state_scan(f, 2, &h, skip_slabs);

    fclose(f);
    if (ok) {
        nCurrentFrame = h.frame;
        BurnRecalcPal();
#ifdef __PS3__
        if (!is_bench) {
            char succ_msg[128];
            snprintf(succ_msg, sizeof(succ_msg), "State loaded: %s (frame %u, %u MB)%s", base, h.frame,
                     (unsigned)((sizeof(h) + (unsigned long long)h.bytes + 8ULL*h.areas + (1<<19)) >> 20),
                     is_sta2 ? " [legacy: VRAM missing]" : "");
            ps3_savestate_osd(succ_msg, 180);
        }
#endif
    } else {
#ifdef __PS3__
        if (!is_bench) {
            char err_msg[128];
            snprintf(err_msg, sizeof(err_msg), "Load failed: %s corrupted!", base);
            ps3_savestate_osd(err_msg, 180);
        }
#endif
    }
    return ok;
}
extern "C" int ps3_direct_stream_save(const char *path) { return ps3_bench_stream_save(path) ? 1 : 0; }
extern "C" int ps3_direct_stream_load(const char *path) { return ps3_bench_stream_load(path) ? 1 : 0; }

extern "C" bool __wrap_content_save_state(const char *path, bool save_to_disk, bool autosave)
{
    if (!save_to_disk) return true;
    if (!path || !*path) return false;
    return ps3_bench_stream_save(path);
}

extern "C" bool __wrap_content_load_state(const char *path, bool load_to_backup_buffer, bool autoload)
{
    if (load_to_backup_buffer) return true;
    if (!path || !*path) return false;
    return ps3_bench_stream_load(path);
}

#endif
