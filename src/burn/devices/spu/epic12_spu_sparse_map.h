#ifndef EPIC12_SPU_SPARSE_MAP_H
#define EPIC12_SPU_SPARSE_MAP_H
/* Host prototype of the packed SPU staging address map. Addresses are 16-byte lines. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

struct sparse_span {
    uint32_t first;
    uint16_t length;
    uint16_t offset;
};

static inline void sparse_sift(struct sparse_span *items, unsigned root, unsigned count)
{
    struct sparse_span value = items[root];
    for (unsigned child = root * 2 + 1; child < count; child = root * 2 + 1) {
        if (child + 1 < count && items[child].first < items[child + 1].first)
            ++child;
        if (items[child].first <= value.first)
            break;
        items[root] = items[child];
        root = child;
    }
    items[root] = value;
}

/* Raw scratch is reusable once the bounded output map is built. */
static inline int sparse_sort_merge(struct sparse_span *items, unsigned count,
                                    struct sparse_span *out, unsigned capacity)
{
    for (unsigned i = count / 2; i; --i)
        sparse_sift(items, i - 1, count);
    for (unsigned i = count; i > 1; --i) {
        struct sparse_span end = items[i - 1];
        items[i - 1] = items[0];
        items[0] = end;
        sparse_sift(items, 0, i - 1);
    }
    unsigned used = 0;
    for (unsigned i = 0; i < count; ++i) {
        struct sparse_span next = items[i];
        if (!next.length || next.first >= (1u << 28) ||
            next.length > 1024 - (next.first & 1023))
            return -1;
        if (used) {
            struct sparse_span *last = out + used - 1;
            unsigned end = last->first + last->length;
            if ((next.first >> 10) == (last->first >> 10) && next.first <= end) {
                unsigned next_end = next.first + next.length;
                if (next_end > end)
                    last->length = (uint16_t)(next_end - last->first);
                continue;
            }
        }
        if (used == capacity)
            return -1;
        next.offset = 0;
        out[used++] = next;
    }
    return (int)used;
}

static inline int sparse_insert(struct sparse_span *spans, unsigned *count, unsigned capacity,
                  uint32_t first, uint32_t length)
{
    if (!length || first >= (1u << 28) || length > 1024 - (first & 1023))
        return 0;
    uint32_t end = first + length;
    unsigned lo = 0, hi = *count;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2;
        if (spans[mid].first + spans[mid].length < first)
            lo = mid + 1;
        else
            hi = mid;
    }
    unsigned begin = lo;
    while (begin < *count && spans[begin].first >> 10 != first >> 10 &&
           spans[begin].first < first)
        ++begin;
    unsigned after = begin;
    if (begin < *count && spans[begin].first <= first &&
        end <= spans[begin].first + spans[begin].length)
        return 1;
    while (after < *count && spans[after].first <= end &&
           spans[after].first >> 10 == first >> 10) {
        uint32_t span_end = spans[after].first + spans[after].length;
        if (spans[after].first < first)
            first = spans[after].first;
        if (span_end > end)
            end = span_end;
        ++after;
    }
    unsigned next = *count - (after - begin) + 1;
    if (next > capacity)
        return 0;
    if (after != begin + 1 && after != *count)
        memmove(spans + begin + 1, spans + after, (*count - after) * sizeof(*spans));
    spans[begin] = (struct sparse_span){first, (uint16_t)(end - first), 0};
    *count = next;
    return 1;
}

static inline int sparse_layout(struct sparse_span *spans, unsigned count, unsigned max_lines)
{
    unsigned offset = 0;
    for (unsigned i = 0; i < count; ++i) {
        if (offset + spans[i].length > max_lines || offset > UINT16_MAX)
            return 0;
        spans[i].offset = (uint16_t)offset;
        offset += spans[i].length;
    }
    return (int)offset;
}

static inline int sparse_find(const struct sparse_span *spans, unsigned count,
                uint32_t first, uint32_t length)
{
    unsigned lo = 0, hi = count;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2;
        if (spans[mid].first <= first)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (!lo || !length)
        return -1;
    const struct sparse_span *span = &spans[lo - 1];
    uint32_t delta = first - span->first;
    if (delta >= span->length || length > span->length - delta)
        return -1;
    return span->offset + delta;
}

/* Map dirty spans onto the already loaded union. Gaps in local offsets
 * require another MFC list, whose local destination/source is implicit. */
static inline int sparse_bind_dirty(const struct sparse_span *staged, unsigned staged_count,
                      struct sparse_span *dirty, unsigned dirty_count)
{
    for (unsigned i = 0; i < dirty_count; ++i) {
        int offset = sparse_find(staged, staged_count, dirty[i].first, dirty[i].length);
        if (offset < 0)
            return 0;
        dirty[i].offset = (uint16_t)offset;
    }
    return 1;
}

static inline unsigned sparse_list_count(const struct sparse_span *spans, unsigned count,
                           unsigned list_capacity)
{
    if (!list_capacity)
        return 0;
    unsigned lists = 0, used = 0, next_offset = 0;
    for (unsigned i = 0; i < count; ++i) {
        const struct sparse_span *span = &spans[i];
        if (!used || used == list_capacity || span->offset != next_offset) {
            ++lists;
            used = 0;
        }
        ++used;
        next_offset = span->offset + span->length;
    }
    return lists;
}

/* Called after the final pixel job, once staging data is no longer read. */
static inline unsigned sparse_compact_dirty(unsigned char *data, struct sparse_span *dirty,
                              unsigned count, unsigned staged_lines)
{
    unsigned end = 0;
    for (unsigned i = 0; i < count; ++i) {
        unsigned start = dirty[i].offset;
        if (!dirty[i].length || start < end || start + dirty[i].length > staged_lines)
            return 0;
        end = start + dirty[i].length;
    }
    unsigned used = 0;
    for (unsigned i = 0; i < count; ++i) {
        unsigned start = dirty[i].offset;
        unsigned length = dirty[i].length;
        if (used != start)
            memmove(data + used * 16u, data + start * 16u, length * 16u);
        dirty[i].offset = (uint16_t)used;
        used += length;
    }
    return used;
}
#endif
