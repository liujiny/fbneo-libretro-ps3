#ifndef FBNEO_EPIC12_COMMAND_SNAPSHOT_H
#define FBNEO_EPIC12_COMMAND_SNAPSHOT_H
#include <string.h>
/* Both buffers use power-of-two byte masks. Preserve guest address indexing
 * while copying a bounded immutable command stream, including upload data. */
static bool epic12_snapshot_copy(void *destination, unsigned capacity,
    const void *source, unsigned source_mask, unsigned address, unsigned bytes)
{
    if (!capacity || (capacity & (capacity-1)) || bytes > capacity ||
        source_mask == ~0u || ((source_mask+1) & source_mask)) return false;
    unsigned char *dst = (unsigned char *)destination;
    const unsigned char *src = (const unsigned char *)source;
    while (bytes) {
        const unsigned so = address & source_mask, off = address & (capacity-1);
        unsigned n = capacity-off;
        if (n > source_mask+1-so) n = source_mask+1-so;
        if (n > bytes) n = bytes;
        memcpy(dst+off,src+so,n);
        address += n; bytes -= n;
    }
    return true;
}
#endif
