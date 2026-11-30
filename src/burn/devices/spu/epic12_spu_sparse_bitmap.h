#ifndef EPIC12_SPU_SPARSE_BITMAP_H
#define EPIC12_SPU_SPARSE_BITMAP_H
#include <stdint.h>
#include <string.h>

enum { SLOTS = 1024, MAX_USED = 768 };
struct bitmap_slot {
    uint32_t key;
    uint32_t touched[2], dirty[2];
    unsigned offset;
};
struct bitmap_map {
    struct bitmap_slot slot[SLOTS];
    unsigned used;
    unsigned probes;
};

struct bitmap_run {
    uint32_t line;
    uint32_t offset;
    uint32_t length;
};

static inline unsigned bitmap_layout(struct bitmap_map *map)
{
    unsigned offset = 0;
    for (unsigned i = 0; i < SLOTS; ++i) {
        struct bitmap_slot *slot = &map->slot[i];
        slot->offset = offset;
        offset += __builtin_popcount(slot->touched[0]) +
                  __builtin_popcount(slot->touched[1]);
    }
    return offset;
}

/* Find one contiguous fragment within a 32-line mask. The caller loops
 * across fragments when the original row crosses a mask boundary. */
static inline int bitmap_find(const struct bitmap_map *map, uint32_t line, unsigned length,
                struct bitmap_run *out)
{
    if (!length || line >= (1u << 28))
        return 0;
    uint32_t key = (line >> 6) + 1;
    unsigned index = (key * UINT32_C(2654435761)) >> 22;
    while (map->slot[index].key && map->slot[index].key != key)
        index = (index + 1) & (SLOTS - 1);
    const struct bitmap_slot *slot = &map->slot[index];
    if (!slot->key)
        return 0;
    unsigned half = (line >> 5) & 1u;
    unsigned bit = line & 31u;
    unsigned take = 32u - bit;
    if (length < take)
        take = length;
    uint32_t word = slot->touched[half];
    uint32_t mask = (UINT32_MAX >> (32 - take)) << bit;
    if ((word & mask) != mask)
        return 0;
    unsigned offset = slot->offset + __builtin_popcount(word & ((1u << bit) - 1u));
    if (half)
        offset += __builtin_popcount(slot->touched[0]);
    *out = (struct bitmap_run){line, offset, take};
    return 1;
}

/* Iterate each bitmap in one fixed order so GET and PUT use compatible
 * packed layouts. Split by half-word so shifts remain valid. */
static inline int bitmap_runs(const struct bitmap_map *map, struct bitmap_run *out,
                unsigned capacity, int dirty)
{
    unsigned count = 0, offset = 0;
    for (unsigned i = 0; i < SLOTS; ++i) {
        const struct bitmap_slot *slot = &map->slot[i];
        if (!slot->key)
            continue;
        for (unsigned half = 0; half < 2; ++half) {
            uint32_t bits = dirty ? slot->dirty[half] : slot->touched[half];
            while (bits) {
                unsigned first = __builtin_ctz(bits);
                uint32_t rest = bits >> first;
                unsigned length = rest == UINT32_MAX ? 32 : __builtin_ctz(~rest);
                if (count == capacity)
                    return -1;
                out[count++] = (struct bitmap_run){
                    (slot->key - 1) * 64u + half * 32u + first, offset, length
                };
                offset += length;
                bits &= ~((UINT32_MAX >> (32 - length)) << first);
            }
        }
    }
    return (int)count;
}

static inline int bitmap_add(struct bitmap_map *map, uint32_t line, unsigned length, int dirty)
{
    if (!length || line >= (1u << 28) || length > (1u << 28) - line)
        return 0;
    while (length) {
        uint32_t key = (line >> 6) + 1;
        unsigned index = (key * UINT32_C(2654435761)) >> 22;
        while (map->slot[index].key && map->slot[index].key != key) {
            ++map->probes;
            index = (index + 1) & (SLOTS - 1);
        }
        ++map->probes;
        struct bitmap_slot *slot = &map->slot[index];
        if (!slot->key) {
            if (map->used == MAX_USED)
                return 0;
            slot->key = key;
            ++map->used;
        }
        unsigned bit = line & 31u;
        unsigned take = 32 - bit;
        if (length < take)
            take = length;
        uint32_t mask = (UINT32_MAX >> (32 - take)) << bit;
        unsigned half = (line >> 5) & 1u;
        slot->touched[half] |= mask;
        if (dirty)
            slot->dirty[half] |= mask;
        line += take;
        length -= take;
    }
    return 1;
}
#endif
