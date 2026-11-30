#ifndef CV1K_FLASH_AHEAD_H
#define CV1K_FLASH_AHEAD_H
#include "cv1k_flash_ahead_policy.h"
#ifndef CV1K_FLASH_AHEAD_HOST_TEST
#include <sys/ppu_thread.h>
#include <sys/synchronization.h>
#include <sys/sys_time.h>
#endif

/* One immutable positioned read in flight, separate fd, bounded lookahead.
 * A demand may wait for an existing read of its page. Completion alone
 * never starts another speculative read ahead of that demand. */
struct Cv1kFlashAhead {
    Cv1kFlashAheadPolicy policy;
    sys_semaphore_t work,done;
    sys_ppu_thread_t thread;
    unsigned char *data;
    int fd;
    unsigned page_size;
    bool live,stopping;
    unsigned job_slot,job_base,job_pages;
    bool job_success;
    unsigned requests,hits,misses,submitted,failed;
#if CV1K_FLASH_AHEAD_PROFILE
    struct Sample { unsigned base,pages; uint64_t us; bool ok; } samples[64];
    unsigned sample_count;
#endif
    static void fence() {
#ifdef CV1K_FLASH_AHEAD_HOST_TEST
        __sync_synchronize();
#else
        __asm__ volatile("sync" ::: "memory");
#endif
    }
    static void entry(uint64_t arg) {
        Cv1kFlashAhead *self=(Cv1kFlashAhead *)(uintptr_t)arg;
        for (;;) {
            if(sys_semaphore_wait(self->work,0)) continue;
            fence(); if(self->stopping) break;
            uint64_t got=0;
#if CV1K_FLASH_AHEAD_PROFILE
            uint64_t begin=sys_time_get_system_time();
#endif
            const uint64_t bytes=(uint64_t)self->job_pages*self->page_size;
            self->job_success=cellFsReadWithOffset(self->fd,
                (uint64_t)self->job_base*self->page_size,
                self->data+(size_t)self->job_slot*Cv1kFlashAheadPolicy::Window*self->page_size,
                bytes,&got)==CELL_FS_SUCCEEDED && got==bytes;
#if CV1K_FLASH_AHEAD_PROFILE
            if(self->sample_count<64) {
                Sample &s=self->samples[self->sample_count++];
                s.base=self->job_base;s.pages=self->job_pages;
                s.us=sys_time_get_system_time()-begin;s.ok=self->job_success;
            }
#endif
            fence(); sys_semaphore_post(self->done,1);
        }
        sys_ppu_thread_exit(0);
    }
    void poll(bool wait) {
        if(!live || policy.pending<0) return;
        if(wait) { while(sys_semaphore_wait(done,0)) {} }
        else if(sys_semaphore_trywait(done)) return;
        fence(); if(!job_success) ++failed;
        policy.complete(job_success);
        kick_prefetch();
    }
    void start(const char *path,unsigned bytes,unsigned size) {
        /* Caller must stop an existing instance first. */
        live=false;stopping=false;data=NULL;fd=-1;page_size=size;
        requests=hits=misses=submitted=failed=0;
#if CV1K_FLASH_AHEAD_PROFILE
        sample_count=0;
#endif
        policy.reset(size ? bytes/size : 0);
        if(!size || size>2112 || bytes%size) return;
        if(cellFsOpen(path,CELL_FS_O_RDONLY,&fd,NULL,0)!=CELL_FS_SUCCEEDED) { fd=-1;return; }
        data=(unsigned char *)BurnMalloc((size_t)Cv1kFlashAheadPolicy::Slots*Cv1kFlashAheadPolicy::Window*size);
        if(!data) { cellFsClose(fd);fd=-1;return; }
        sys_semaphore_attribute_t attr;sys_semaphore_attribute_initialize(attr);
        if(sys_semaphore_create(&work,&attr,0,1)) { release();return; }
        if(sys_semaphore_create(&done,&attr,0,1)) {
            sys_semaphore_destroy(work);release();return;
        }
        sys_ppu_thread_t current;int priority=1001;
        if(!sys_ppu_thread_get_id(&current)) sys_ppu_thread_get_priority(current,&priority);
        fence();
        if(sys_ppu_thread_create(&thread,entry,(uint64_t)(uintptr_t)this,
                priority,64*1024,SYS_PPU_THREAD_CREATE_JOINABLE,"cv1k_flash_io")) {
            sys_semaphore_destroy(done);sys_semaphore_destroy(work);release();return;
        }
        live=true;
        policy.selected=0;
        Cv1kFlashAheadPolicy::Stream &st=policy.stream[0];
        st.first=0;st.used=1;st.live=true;
        policy.configure(st.first,0);
        policy.configure(st.first^1,Cv1kFlashAheadPolicy::Window);
        kick_prefetch();
    }
    void release() {
        if(fd>=0)cellFsClose(fd);fd=-1;
        if(data)BurnFree(data);data=NULL;
    }
    void kick_prefetch() {
        if(!live || policy.pending>=0) return;
        int j=policy.request();
        if(j>=0) {
            job_slot=(unsigned)j;job_base=policy.slot[j].base;job_pages=policy.slot[j].pages;
            fence();
            if(sys_semaphore_post(work,1)) { policy.complete(false);++failed; }
            else ++submitted;
        }
    }
    void on_demand_miss_serviced(unsigned row) {
        if(!live || row>=policy.total) return;
        poll(false);
        policy.advance_after_demand(row);
        kick_prefetch();
    }
    void hint(unsigned page) {
        if(!live || page>=policy.total) return;
        poll(false);
        for (unsigned s=0; s<Cv1kFlashAheadPolicy::Streams; ++s) {
            if (policy.stream[s].live &&
                (policy.contains(policy.stream[s].first, page) ||
                 policy.contains(policy.stream[s].first^1, page))) {
                return;
            }
        }
        policy.access(page);
        kick_prefetch();
    }
    bool read(unsigned row,void *dst,unsigned len) {
        if(!live || !dst || len>page_size || row>=policy.total) return false;
        poll(false);
        if(policy.pending>=0 && policy.contains((unsigned)policy.pending,row)) {
            poll(true);
        }
        ++requests;
        int i=policy.access(row);
        if(i>=0) {
            memcpy(dst,data+((size_t)i*Cv1kFlashAheadPolicy::Window+row-policy.slot[i].base)*page_size,len);
            ++hits;
            kick_prefetch();
        } else {
            ++misses;
            kick_prefetch();
        }
        return i>=0;
    }
    void stop() {
        if(!live) return;
        poll(true);stopping=true;fence();sys_semaphore_post(work,1);
        uint64_t result=0;sys_ppu_thread_join(thread,&result);
        sys_semaphore_destroy(done);sys_semaphore_destroy(work);live=false;
#if CV1K_FLASH_AHEAD_PROFILE
        FILE *f=fopen("/dev_hdd0/tmp/cv1k_flash_ahead.log","w");
        if(f) {
            fprintf(f,"requests=%u hits=%u misses=%u submitted=%u failed=%u data_bytes=%u\n",
                requests,hits,misses,submitted,failed,(unsigned)(Cv1kFlashAheadPolicy::Slots*Cv1kFlashAheadPolicy::Window*page_size));
            for(unsigned i=0;i<sample_count;++i)fprintf(f,"base=%u pages=%u us=%llu ok=%u\n",samples[i].base,samples[i].pages,(unsigned long long)samples[i].us,(unsigned)samples[i].ok);
            fclose(f);
        }
#endif
        release();policy.reset(0);
    }
};
static Cv1kFlashAhead cv1k_flash_ahead;
#endif
