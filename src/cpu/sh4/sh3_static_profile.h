#ifndef SH3_STATIC_PROFILE_H
#define SH3_STATIC_PROFILE_H
#if SH3_STATIC_PROFILE >= 2
/* Dense two-stage profiling: 4 KiB RAM pages, then exact instruction PCs in
 * one selected 8 KiB region. Every sample goes into a bucket, including ROM
 * and out-of-range PCs. The 16 KiB array fits the existing diagnostic budget.
 * Counts describe sampled native instructions, not host execution time. */
extern "C" int sh3_static_profile_active;
static UINT32 sh3_static_profile_bins[4096];
static UINT32 sh3_static_profile_totals[3];
static UINT32 sh3_static_profile_rom, sh3_static_profile_other;
static UINT32 sh3_static_profile_sample_tick;
#ifndef SH3_STATIC_PROFILE_PC_BASE
#define SH3_STATIC_PROFILE_PC_BASE 0x0c000000u
#endif
static void sh3_static_profile_record(UINT32 pc, unsigned kind)
{
    if (!sh3_static_profile_active) return;
    ++sh3_static_profile_totals[kind];
    if (kind != 2) return;
    const UINT32 physical = pc & 0x1fffffffu;
#if SH3_STATIC_PROFILE == 2
    if (physical >= 0x0c000000u && physical < 0x0d000000u)
        ++sh3_static_profile_bins[(physical - 0x0c000000u) >> 12];
    else if (physical < 0x00400000u) ++sh3_static_profile_rom;
    else ++sh3_static_profile_other;
#else
    if (physical >= SH3_STATIC_PROFILE_PC_BASE &&
        physical - SH3_STATIC_PROFILE_PC_BASE < 8192 && !(physical & 1))
        ++sh3_static_profile_bins[(physical - SH3_STATIC_PROFILE_PC_BASE) >> 1];
    else ++sh3_static_profile_other;
#endif
}
static void sh3_static_profile_dump(FILE *out)
{
    fprintf(out, "dense mode=%u base=%08x measured_window_only=1\n",
        SH3_STATIC_PROFILE, (unsigned)SH3_STATIC_PROFILE_PC_BASE);
    for (unsigned k = 0; k < 3; ++k)
        fprintf(out, "total kind=%u count=%u dropped=0\n", k, sh3_static_profile_totals[k]);
    fprintf(out, "outside rom=%u other=%u\n", sh3_static_profile_rom, sh3_static_profile_other);
    for (unsigned i = 0; i < 4096; ++i) if (sh3_static_profile_bins[i]) {
#if SH3_STATIC_PROFILE == 2
        fprintf(out, "page %08x %u\n", 0x0c000000u + (i << 12), sh3_static_profile_bins[i]);
#else
        fprintf(out, "pc %08x %u\n", SH3_STATIC_PROFILE_PC_BASE + (i << 1), sh3_static_profile_bins[i]);
#endif
    }
}
#else
/* Diagnostic-only counts. No clock reads or I/O in the execution loop.
 * kind 0: static block entries; 1: native span entries; 2: native PC samples.
 * Overflow is explicit, so a full table cannot masquerade as full coverage. */
struct Sh3StaticProfileEntry { UINT32 key, count; };
static Sh3StaticProfileEntry sh3_static_profile_entries[2048];
static UINT32 sh3_static_profile_totals[3], sh3_static_profile_dropped[3];
static UINT32 sh3_static_profile_sample_tick;
static void sh3_static_profile_record(UINT32 pc, unsigned kind)
{
    const UINT32 key = ((pc & 0x1fffffffu) | (kind << 29)) + 1;
    const unsigned base = kind == 0 ? 0 : (kind == 1 ? 512 : 1024);
    const unsigned mask = kind == 2 ? 1023 : 511;
    const unsigned limit = kind == 0 ? 512 : 16;
    unsigned slot = ((pc >> 1) ^ (pc >> 12)) & mask;
    ++sh3_static_profile_totals[kind];
    for (unsigned i = 0; i < limit; ++i, slot = (slot + 1) & mask) {
        Sh3StaticProfileEntry &entry = sh3_static_profile_entries[base + slot];
        if (!entry.key || entry.key == key) {
            entry.key = key;
            ++entry.count;
            return;
        }
    }
    ++sh3_static_profile_dropped[kind];
}
static void sh3_static_profile_dump(FILE *out)
{
    for (unsigned k = 0; k < 3; ++k)
        fprintf(out, "total kind=%u count=%u dropped=%u\n", k,
            sh3_static_profile_totals[k], sh3_static_profile_dropped[k]);
    for (unsigned i = 0; i < 2048; ++i) {
        const Sh3StaticProfileEntry &entry = sh3_static_profile_entries[i];
        if (entry.key) {
            const UINT32 value = entry.key - 1;
            fprintf(out, "%u %08x %u\n", value >> 29,
                value & 0x1fffffffu, entry.count);
        }
    }
}
#endif
#endif
