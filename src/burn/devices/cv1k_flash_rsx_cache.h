/* Read-only RSX VRAM flash mirror with 960 KiB DMA bounce window.
 * Supports both Cell SDK (PSGL + CellGcm) and PSL1GHT (librsx direct).
 * Existing XDR demand caching and VFS writes remain authoritative. */
#if defined(__PSL1GHT__)
#include <rsx/rsx.h>
#include <rsx/gcm_sys.h>
#include <rsx/nv40.h>
#include <lv2/systime.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
extern "C" gcmContextData *ps3_rsx_ensure_context(void);
extern "C" s32 rsxContextCallback(gcmContextData *context, u32 count);
static void *flash_rsx_vram_buf;
static void flash_rsx_log_msg(const char *msg, int trunc)
{
    int fd = open("/dev_hdd0/tmp/cv1k_flash_rsx.log",
                  O_WRONLY | O_CREAT | (trunc ? O_TRUNC : O_APPEND), 0666);
    if (fd < 0) return;
    size_t len = strlen(msg);
    if (len > 0) { if (write(fd, msg, len) < 0) {} }
    close(fd);
}
#else
#include <PSGL/psgl.h>
#include <GLES/gl.h>
#include <GLES/glext.h>
#include <cell/gcm.h>
#include <sys/sys_time.h>
static PSGLcontext *flash_rsx_context;
static GLuint flash_rsx_buffer;
#endif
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
static uint32_t flash_rsx_host_offset, flash_rsx_local_offset;
static bool flash_rsx_host_memalign;
#if defined(__PSL1GHT__)
static bool flash_rsx_transfer(unsigned offset, unsigned bytes)
{
    if (!flash_rsx_host || !flash_rsx_data || bytes>CV1K_FLASH_RSX_WINDOW_BYTES) return false;
    if (!bytes) return true;
    gcmContextData *ctx = ps3_rsx_ensure_context();
    if (!ctx) return false;
    static unsigned flash_rsx_seq = 1;
    static bool logged_xfer_fail = false;
    const unsigned seq = ++flash_rsx_seq;
    volatile uint32_t *lbl = (volatile uint32_t *)gcmGetLabelAddress(240);
    if (!lbl) return false;
    /* Emit subchannel-1 M2MF DMA mode (3 words) + clean 9-word contiguous transfer
     * packet directly, bypassing PSL1GHT's buggy rsxSetTransferData() loop and
     * avoiding rsxSetTransferDataOffset()'s extra trailing OFFSET_OUT=0 write. */
    rsxSetTransferDataMode(ctx, GCM_TRANSFER_LOCAL_TO_MAIN);
    if (((uintptr_t)ctx->current + 9u * sizeof(u32)) > (uintptr_t)ctx->end) {
        if (rsxContextCallback(ctx, 9u) != 0) {
            if (!logged_xfer_fail) {
                logged_xfer_fail = true;
                char buf[160];
                snprintf(buf, sizeof(buf),
                    "XFER_FAIL reason=cb_callback off=0x%x bytes=%u seq=%u transfers=%u\n",
                    offset, bytes, seq, flash_rsx_transfers);
                flash_rsx_log_msg(buf, 0);
            }
            return false;
        }
    }
    u32 *cmd = (u32 *)(uintptr_t)ctx->current;
    cmd[0] = (8u << 18) | (1u << 13) | NV_MEMORY_TO_MEMORY_FORMAT_OFFSET_IN;
    cmd[1] = flash_rsx_local_offset + offset;
    cmd[2] = flash_rsx_host_offset + 4096u;
    cmd[3] = 0u; /* PITCH_IN: contiguous */
    cmd[4] = 0u; /* PITCH_OUT: contiguous */
    cmd[5] = bytes;
    cmd[6] = 1u;
    cmd[7] = (1u << 8) | 1u; /* FORMAT: outbytes=1, inbytes=1 */
    cmd[8] = 0u; /* BUF_NOTIFY */
    ctx->current = cmd + 9;
    rsxSetWriteBackendLabel(ctx, 240, seq);
    rsxFlushBuffer(ctx);
    for (unsigned spin = 0; spin < 2000000u; ++spin) {
        if (*lbl == seq) {
            __asm__ volatile("or 2,2,2" ::: "memory");
            __asm__ volatile("lwsync" ::: "memory");
            return true;
        }
        __asm__ volatile("or 1,1,1" ::: "memory");
    }
    __asm__ volatile("or 2,2,2" ::: "memory");
    if (!logged_xfer_fail) {
        logged_xfer_fail = true;
        char buf[160];
        snprintf(buf, sizeof(buf),
            "XFER_FAIL reason=timeout off=0x%x bytes=%u seq=%u lbl=%u transfers=%u\n",
            offset, bytes, seq, (unsigned)*lbl, flash_rsx_transfers);
        flash_rsx_log_msg(buf, 0);
    }
    return false;
}

static void flash_rsx_release()
{
    flash_rsx_has_dirty = false;
    flash_rsx_dirty_min_off = 0;
    flash_rsx_dirty_max_off = 0;
    memset(flash_rsx_dirty, 0, sizeof(flash_rsx_dirty));
#if defined(CV1K_FLASH_RSX_WINDOW) && CV1K_FLASH_RSX_WINDOW
    flash_rsx_window_size=0;
    flash_rsx_window_offset=0;
#endif
    if (flash_rsx_host) {
        if (gcmUnmapIoAddress(flash_rsx_host_offset)!=0) {
            flash_rsx_size=0;
            flash_rsx_log_msg("RELEASE unmap_failed=1\n", 0);
            ps3_mem_diag_print("[FLASH RSX CACHE] unmap failed; retaining mapped allocation\n");
            return;
        }
        free(flash_rsx_host);
        flash_rsx_host=NULL;flash_rsx_host_memalign=false;
    }
    if (flash_rsx_vram_buf) {
        rsxFree(flash_rsx_vram_buf);
        flash_rsx_vram_buf=NULL;
    }
    if (flash_rsx_data) {
        char buf[128];
        snprintf(buf, sizeof(buf), "RELEASE pages=%u transfers=%u\n",
            flash_rsx_reads, flash_rsx_transfers);
        flash_rsx_log_msg(buf, 0);
        ps3_mem_diag_print("[FLASH RSX CACHE] released pages=%u transfers=%u\n",flash_rsx_reads,flash_rsx_transfers);
    }
    flash_rsx_data=NULL;
    flash_rsx_size=0;
    flash_rsx_transfers=0;
}

static void flash_rsx_prepare(int fd,unsigned bytes)
{
    if (flash_rsx_attempted || flash_rsx_vram_buf || fd<0 || !bytes) return;
    gcmContextData *ctx = ps3_rsx_ensure_context();
    if (!ctx) {
        flash_rsx_log_msg("PREPARE ok=0 reason=no_ctx\n", 1);
        return;
    }
    flash_rsx_attempted=true;flash_rsx_transfers=0;
    const uint64_t begin=(uint64_t)sysGetSystemTime();
    unsigned scratch_bytes=262144u;
    unsigned char *scratch=(unsigned char*)memalign(128,scratch_bytes);
    if (!scratch) {
        scratch_bytes=65536u;
        scratch=(unsigned char*)memalign(128,scratch_bytes);
    }
    if (!scratch) {
        flash_rsx_log_msg("PREPARE ok=0 reason=no_scratch\n", 1);
        return;
    }
    flash_rsx_vram_buf = rsxMemalign(128, bytes);
    bool ok = (flash_rsx_vram_buf != NULL);
    unsigned loaded=0;
    s32 rc_off = -1, rc_mm = -1;
    while (ok && loaded<bytes) {
        const unsigned count=bytes-loaded<scratch_bytes ? bytes-loaded:scratch_bytes;
        ok=serflash_native_read_at(fd,loaded,scratch,count);
        if (!ok) break;
        memcpy((unsigned char*)flash_rsx_vram_buf+loaded,scratch,count);
        loaded+=count;
    }
    if (ok) {
        flash_rsx_data=(const unsigned char*)flash_rsx_vram_buf;
        u32 off = 0;
        rc_off = gcmAddressToOffset(flash_rsx_vram_buf, &off);
        ok = (rc_off == 0);
        if (ok) {
            flash_rsx_local_offset = (uint32_t)off;
            void *mbuf = memalign(1024*1024, 1024*1024);
            u32 io_off = 0;
            rc_mm = mbuf ? gcmMapMainMemory(mbuf, 1024*1024, &io_off) : -1;
            if (mbuf && rc_mm == 0) {
                flash_rsx_host = (unsigned char*)mbuf;
                flash_rsx_host_offset = (uint32_t)io_off;
                flash_rsx_host_memalign = true;
                ps3_mem_diag_print("[FLASH RSX CACHE] PSL1GHT MapMainMemory 1MiB DMA buffer ready\n");
            } else {
                if (mbuf) free(mbuf);
                ps3_mem_diag_print("[FLASH RSX CACHE] MapMainMemory(mbuf=%p rc=0x%x) failed; using direct memcpy fallback\n", mbuf, (unsigned)rc_mm);
            }
        }
    }
    free(scratch);
    const unsigned long long us = (unsigned long long)((uint64_t)sysGetSystemTime()-begin);
    {
        char buf[224];
        snprintf(buf, sizeof(buf),
            "PREPARE ok=%u dma=%u vram=%p bytes=%u loaded=%u local_off=0x%x host_off=0x%x rc_off=0x%x rc_mm=0x%x us=%llu\n",
            (unsigned)ok, (unsigned)(flash_rsx_host != NULL), flash_rsx_vram_buf,
            bytes, loaded, (unsigned)flash_rsx_local_offset, (unsigned)flash_rsx_host_offset,
            (unsigned)rc_off, (unsigned)rc_mm, us);
        flash_rsx_log_msg(buf, 1);
    }
    if (ok) flash_rsx_size=bytes;
    else flash_rsx_release();
    ps3_mem_diag_print("[FLASH RSX CACHE] dma=%u ready=%u bytes=%u loaded=%u startup_us=%llu verify=0\n",
        (unsigned)(flash_rsx_host != NULL), (unsigned)ok,bytes,loaded,us);
}
#else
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
    flash_rsx_has_dirty = false;
    flash_rsx_dirty_min_off = 0;
    flash_rsx_dirty_max_off = 0;
    memset(flash_rsx_dirty, 0, sizeof(flash_rsx_dirty));
#if defined(CV1K_FLASH_RSX_WINDOW) && CV1K_FLASH_RSX_WINDOW
    flash_rsx_window_size=0;
    flash_rsx_window_offset=0;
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
#endif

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
