/* Experimental, Cell SDK only. The PSGL allocator owns this read-only mirror.
 * Existing XDR demand caching and VFS writes remain authoritative. */
#include <PSGL/psgl.h>
#include <GLES/gl.h>
#include <GLES/glext.h>
#include <cell/gcm.h>
#include <sys/sys_time.h>

static PSGLcontext *flash_rsx_context;
static GLuint flash_rsx_buffer;
static const unsigned char *flash_rsx_data;
static unsigned flash_rsx_size, flash_rsx_reads;
static bool flash_rsx_attempted;
static unsigned flash_rsx_transfers;
static unsigned flash_rsx_dirty[2048];
static bool flash_rsx_has_dirty;
static uint64_t flash_rsx_dirty_min_off, flash_rsx_dirty_max_off;
static inline void flash_rsx_mark_dirty(unsigned row)
{
    if (row < 65536u) {
        flash_rsx_dirty[row >> 5] |= (1u << (row & 31u));
        const uint64_t lo = (uint64_t)row * 2112u;
        const uint64_t hi = lo + 2112u;
        if (!flash_rsx_has_dirty) {
            flash_rsx_dirty_min_off = lo;
            flash_rsx_dirty_max_off = hi;
            flash_rsx_has_dirty = true;
        } else {
            if (lo < flash_rsx_dirty_min_off) flash_rsx_dirty_min_off = lo;
            if (hi > flash_rsx_dirty_max_off) flash_rsx_dirty_max_off = hi;
        }
    }
}
static inline bool flash_rsx_range_dirty(uint64_t offset, unsigned bytes)
{
    if (__builtin_expect(!flash_rsx_has_dirty, 1)) return false;
    if (offset >= flash_rsx_dirty_max_off ||
        offset + (bytes ? bytes : 1u) <= flash_rsx_dirty_min_off) return false;
    const unsigned r0 = (unsigned)(offset / 2112u);
    const unsigned r1 = (unsigned)((offset + (bytes ? bytes - 1u : 0u)) / 2112u);
    for (unsigned r = r0; r <= r1; ++r) {
        if (r < 65536u && (flash_rsx_dirty[r >> 5] & (1u << (r & 31u)))) return true;
    }
    return false;
}
#if defined(CV1K_FLASH_RSX_WINDOW) && CV1K_FLASH_RSX_WINDOW
static unsigned flash_rsx_window_offset, flash_rsx_window_size;
#endif
#ifndef CV1K_FLASH_RSX_WINDOW_BYTES
#define CV1K_FLASH_RSX_WINDOW_BYTES 65536u
#endif
#if CV1K_FLASH_RSX_WINDOW_BYTES < 65536 || CV1K_FLASH_RSX_WINDOW_BYTES > (1024*1024-4096)
#error Invalid RSX flash read window size
#endif
/* A PSGL-owned mapped XDR allocation. First 4 KiB hold commands; the next
 * configured window is DMA destination. Mirror mapping pins its allocator address. */
static unsigned char *flash_rsx_host;
static GLuint flash_rsx_host_offset, flash_rsx_local_offset;
static bool flash_rsx_host_memalign;
static bool flash_rsx_transfer(unsigned offset, unsigned bytes)
{
    if (!flash_rsx_host || !flash_rsx_data || bytes>CV1K_FLASH_RSX_WINDOW_BYTES) return false;
    if (!bytes) return true;
    static unsigned flash_rsx_seq = 1;
    const unsigned seq = ++flash_rsx_seq;
    volatile uint32_t *lbl = cellGcmGetLabelAddress(240);
    if (flash_rsx_host_memalign && gCellGcmCurrentContext) {
        if (::cellGcmSetTransferData(gCellGcmCurrentContext, CELL_GCM_TRANSFER_LOCAL_TO_MAIN,
                flash_rsx_host_offset+4096,bytes,flash_rsx_local_offset+offset,
                bytes,bytes,1)!=CELL_OK) return false;
        ::cellGcmSetWriteBackEndLabel(gCellGcmCurrentContext, 240, seq);
        ::cellGcmFlush(gCellGcmCurrentContext);
        if (lbl) {
            for (unsigned spin = 0; spin < 2000000u; ++spin) {
                if (*lbl == seq) {
#if defined(__PPU__)
                    __asm__ volatile("or 2,2,2" ::: "memory");
#endif
                    __asm__ volatile("lwsync" ::: "memory");
                    return true;
                }
#if defined(__PPU__)
                __asm__ volatile("or 1,1,1" ::: "memory");
#endif
            }
#if defined(__PPU__)
            __asm__ volatile("or 2,2,2" ::: "memory");
#endif
        }
    }
    PSGLcontext *original=psglGetCurrentContext();
    PSGLdevice *device=psglGetCurrentDevice();
    if (!original || !device) return false;
    psglMakeCurrent(flash_rsx_context,device);
    CellGcmContextData commands;
    cellGcmSetupContextData(&commands,(uint32_t*)flash_rsx_host,4096,NULL);
    if (::cellGcmSetTransferData(&commands,CELL_GCM_TRANSFER_LOCAL_TO_MAIN,
            flash_rsx_host_offset+4096,bytes,flash_rsx_local_offset+offset,
            bytes,bytes,1)!=CELL_OK) { psglMakeCurrent(original,device); return false; }
    const unsigned size=(unsigned)((unsigned char*)commands.current-flash_rsx_host);
    if (!size || size>4096) { psglMakeCurrent(original,device); return false; }
    psglPushCommandBuffer(flash_rsx_host,size);
    glFinish();
    const bool ok = (glGetError()==GL_NO_ERROR);
    psglMakeCurrent(original,device);
    return ok;
}

static void flash_rsx_release()
{
#if defined(CV1K_FLASH_RSX_WINDOW) && CV1K_FLASH_RSX_WINDOW
    flash_rsx_window_size=0;
#endif
    if (flash_rsx_host) {
        /* SDK psglFreeCommandBuffer only frees the allocation; explicitly
         * retire the IO mapping before permitting allocator reuse. All DMA
         * submissions above have completed synchronously. On failure retain
         * the allocation and disable reads rather than leave a dangling map. */
        if (cellGcmUnmapIoAddress(flash_rsx_host_offset)!=CELL_OK) {
            flash_rsx_size=0;
            ps3_mem_diag_print("[FLASH RSX CACHE] unmap failed; retaining mapped allocation\n");
            return;
        }
        if (flash_rsx_host_memalign) free(flash_rsx_host);
        else psglFreeCommandBuffer(flash_rsx_host);
        flash_rsx_host=NULL;flash_rsx_host_memalign=false;
    }
    if (!flash_rsx_context) return;
    PSGLcontext *original=psglGetCurrentContext();
    PSGLdevice *device=psglGetCurrentDevice();
    /* Core unload precedes video teardown. If no device is current, context
     * destruction still owns the buffer; do not dereference a saved device. */
    if (device) {
        psglMakeCurrent(flash_rsx_context,device);
        glBindBuffer(GL_ARRAY_BUFFER,flash_rsx_buffer);
        if (flash_rsx_data) glUnmapBuffer(GL_ARRAY_BUFFER);
        if (flash_rsx_buffer) glDeleteBuffers(1,&flash_rsx_buffer);
        psglMakeCurrent(original,device);
    }
    psglDestroyContext(flash_rsx_context);
    ps3_mem_diag_print("[FLASH RSX CACHE] released pages=%u transfers=%u\n",flash_rsx_reads,flash_rsx_transfers);
    flash_rsx_context=NULL;flash_rsx_buffer=0;flash_rsx_data=NULL;
    flash_rsx_size=0;
}

static void flash_rsx_prepare(int fd,unsigned bytes)
{
    if (flash_rsx_attempted || flash_rsx_context || fd<0 || !bytes) return;
    PSGLcontext *original=psglGetCurrentContext();
    PSGLdevice *device=psglGetCurrentDevice();
    if (!original || !device) return; /* frontend is initialized after driver */
    flash_rsx_attempted=true;flash_rsx_transfers=0;
    const uint64_t begin=sys_time_get_system_time();
    unsigned scratch_bytes=262144u;
    unsigned char *scratch=(unsigned char*)memalign(128,scratch_bytes);
    if (!scratch) {
        scratch_bytes=65536u;
        scratch=(unsigned char*)memalign(128,scratch_bytes);
    }
    if (!scratch) return;
    flash_rsx_context=psglCreateContext();
    if (!flash_rsx_context) { free(scratch);return; }
    psglMakeCurrent(flash_rsx_context,device);
    glGenBuffers(1,&flash_rsx_buffer);
    bool ok=flash_rsx_buffer!=0;
    if (ok) {
        glBindBuffer(GL_ARRAY_BUFFER,flash_rsx_buffer);
        glBufferData(GL_ARRAY_BUFFER,bytes,NULL,GL_STATIC_DRAW);
        ok=glGetError()==GL_NO_ERROR;
    }
    unsigned char *mapped=ok ? (unsigned char*)glMapBuffer(GL_ARRAY_BUFFER,GL_READ_WRITE):NULL;
    CellGcmConfig config;cellGcmGetConfiguration(&config);
    const uintptr_t addr=(uintptr_t)mapped,base=(uintptr_t)config.localAddress;
    ok=mapped && glGetError()==GL_NO_ERROR && addr>=base && bytes<=config.localSize && addr-base<=config.localSize-bytes;
    unsigned loaded=0;
    while (ok && loaded<bytes) {
        const unsigned count=bytes-loaded<scratch_bytes ? bytes-loaded:scratch_bytes;
        uint64_t got=0;
        ok=cellFsReadWithOffset(fd,loaded,scratch,count,&got)==CELL_FS_SUCCEEDED && got==count;
        if (!ok) break;
        memcpy(mapped+loaded,scratch,count);

        loaded+=count;
    }
    if (mapped) glUnmapBuffer(GL_ARRAY_BUFFER);
    if (ok) {
        flash_rsx_data=(const unsigned char*)glMapBuffer(GL_ARRAY_BUFFER,GL_READ_ONLY);
        ok=flash_rsx_data && glGetError()==GL_NO_ERROR;
        if (!ok) ps3_mem_diag_print("[FLASH RSX CACHE] fail ro_map ptr=%p err=0x%x\n", flash_rsx_data, (unsigned)glGetError());
    }
    if (ok) {
        int rc_off = cellGcmAddressToOffset(flash_rsx_data,&flash_rsx_local_offset);
        ok=(rc_off==CELL_OK);
        if (!ok) ps3_mem_diag_print("[FLASH RSX CACHE] fail addr2off rc=0x%x ptr=%p\n", (unsigned)rc_off, flash_rsx_data);
        if (ok) {
            const unsigned want = 4096u + CV1K_FLASH_RSX_WINDOW_BYTES;
            flash_rsx_host=(unsigned char*)psglAllocateCommandBuffer(want,&flash_rsx_host_offset);
            flash_rsx_host_memalign=false;
            if (!flash_rsx_host) {
                void *mbuf = memalign(1024*1024, 1024*1024);
                int rc_mm = mbuf ? cellGcmMapMainMemory(mbuf, 1024*1024, &flash_rsx_host_offset) : -1;
                if (mbuf && rc_mm == CELL_OK) {
                    flash_rsx_host = (unsigned char*)mbuf;
                    flash_rsx_host_memalign = true;
                    ps3_mem_diag_print("[FLASH RSX CACHE] using MapMainMemory 1MiB DMA buffer\n");
                } else {
                    if (mbuf) free(mbuf);
                    ps3_mem_diag_print("[FLASH RSX CACHE] cmd_alloc & MapMainMemory(mbuf=%p rc=0x%x) failed; using direct memcpy fallback\n", mbuf, (unsigned)rc_mm);
                }
            }
        }
    }
#if defined(CV1K_FLASH_RSX_VERIFY) && CV1K_FLASH_RSX_VERIFY
    /* DMA-validate the entire image, not slow PPU reads from local memory. */
    for (unsigned pos=0;ok && pos<bytes;) {
        unsigned count=bytes-pos;
        if (count>CV1K_FLASH_RSX_WINDOW_BYTES) count=CV1K_FLASH_RSX_WINDOW_BYTES;
        ok=flash_rsx_transfer(pos,count);
        for (unsigned part=0;ok && part<count;) {
            const unsigned n=count-part<scratch_bytes ? count-part:scratch_bytes;
            uint64_t got=0;
            ok=cellFsReadWithOffset(fd,pos+part,scratch,n,&got)==CELL_FS_SUCCEEDED && got==n;
            ok=ok && memcmp(flash_rsx_host+4096+part,scratch,n)==0;
            part+=n;
        }
        pos+=count;
    }
#endif
    free(scratch);
    psglMakeCurrent(original,device);
    if (ok) flash_rsx_size=bytes;
    else flash_rsx_release();
    ps3_mem_diag_print("[FLASH RSX CACHE] dma=%u ready=%u bytes=%u loaded=%u startup_us=%llu verify=%u\n",
        (unsigned)(flash_rsx_host != NULL), (unsigned)ok,bytes,loaded,(unsigned long long)(sys_time_get_system_time()-begin),
#if defined(CV1K_FLASH_RSX_VERIFY) && CV1K_FLASH_RSX_VERIFY
        1u
#else
        0u
#endif
    );
}

static bool flash_rsx_read(uint64_t offset,void *dst,unsigned bytes)
{
    if (!flash_rsx_data || offset>flash_rsx_size || bytes>flash_rsx_size-offset) return false;
    if (flash_rsx_range_dirty(offset, bytes)) return false;
    if (!flash_rsx_host) {
        memcpy(dst, flash_rsx_data + offset, bytes);
        ++flash_rsx_reads;
        return true;
    }
#if defined(CV1K_FLASH_RSX_WINDOW) && CV1K_FLASH_RSX_WINDOW
    bool ok=true;
    if (!flash_rsx_window_size || offset<flash_rsx_window_offset ||
            offset+bytes>(uint64_t)flash_rsx_window_offset+flash_rsx_window_size) {
        unsigned win_off=(unsigned)offset;
        if ((win_off & 127u) + bytes <= CV1K_FLASH_RSX_WINDOW_BYTES) win_off &= ~127u;
        unsigned count=flash_rsx_size-win_off;
        if (count>CV1K_FLASH_RSX_WINDOW_BYTES) count=CV1K_FLASH_RSX_WINDOW_BYTES;
        ok=((unsigned)offset-win_off)+bytes<=count && flash_rsx_transfer(win_off,count);
        if (ok) {
            flash_rsx_window_offset=win_off;flash_rsx_window_size=count;
            ++flash_rsx_transfers;
        }
    }
    if (ok) memcpy(dst,flash_rsx_host+4096+(unsigned)offset-flash_rsx_window_offset,bytes);
    if (!ok) { flash_rsx_release();return false; }
#else
    memcpy(dst, flash_rsx_data + offset, bytes);
#endif
    ++flash_rsx_reads;
    return true;
}
