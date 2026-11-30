#ifndef CV1K_FLASH_AHEAD_POLICY_H
#define CV1K_FLASH_AHEAD_POLICY_H
#ifndef CV1K_FLASH_AHEAD_WINDOW
#define CV1K_FLASH_AHEAD_WINDOW 64
#endif

/* Main-thread-only policy. The worker owns only the immutable pending slot.
 * No title, frame, snapshot or recorded page list enters this policy. */
struct Cv1kFlashAheadPolicy {
    enum { Window = CV1K_FLASH_AHEAD_WINDOW, Streams = 8, Slots = Streams * 2 };
    enum { Empty, Loading, Ready, Failed };
    struct Slot { unsigned base, pages, state; } slot[Slots];
    struct Stream { unsigned first, used; bool live; } stream[Streams];
    unsigned total, clock;
    int pending, selected;

    void reset(unsigned pages) {
        total=pages; clock=0; pending=selected=-1;
        for (unsigned i=0;i<Slots;++i) {
            slot[i].base=slot[i].pages=0; slot[i].state=Empty;
        }
        for (unsigned i=0;i<Streams;++i) {
            stream[i].first=i*2; stream[i].used=0; stream[i].live=false;
        }
    }
    void configure(unsigned i,unsigned base) {
        slot[i].base=base;
        slot[i].pages=base<total ? (total-base<Window ? total-base : Window) : 0;
        slot[i].state=Empty;
    }
    bool contains(unsigned i,unsigned page) const {
        return page>=slot[i].base && page-slot[i].base<slot[i].pages;
    }
    /* Returns a completed slot, or -1: callers use their original demand read.
     * Pending slots are never recycled, even when the stream becomes cold. */
    int access(unsigned page) {
        selected=-1;
        if (page>=total) return -1;
        ++clock;
        for (unsigned s=0;s<Streams;++s) {
            if (!stream[s].live) continue;
            unsigned first=stream[s].first, next=first^1;
            if (!contains(first,page) && !contains(next,page)) continue;
            selected=(int)s; stream[s].used=clock;
            if (contains(next,page) && pending!=(int)first) {
                stream[s].first=next;
                configure(first,slot[next].base+Window);
            }
            for (unsigned i=s*2;i<s*2+2;++i)
                if (contains(i,page) && slot[i].state==Ready) return (int)i;
            return -1;
        }
        int victim=-1;
        for (unsigned s=0;s<Streams;++s) {
            if (pending>=0 && (unsigned)pending/2==s) continue;
            if (victim<0 || !stream[s].live ||
                    (stream[victim].live && stream[s].used<stream[victim].used))
                victim=(int)s;
        }
        if (victim<0) return -1;
        selected=victim;
        Stream &st=stream[victim]; st.first=(unsigned)victim*2;
        st.used=clock; st.live=true;
        configure(st.first,page); configure(st.first^1,page+Window);
        return -1;
    }
    void advance_after_demand(unsigned page) {
        unsigned next_page=page+1;
        if (next_page>=total) return;
        if (selected>=0 && stream[selected].live) {
            unsigned first=stream[selected].first;
            if (slot[first].base==page && slot[first].state==Empty) {
                configure(first,next_page);
                configure(first^1,next_page+Window);
                return;
            }
        }
        for (unsigned s=0;s<Streams;++s) {
            if (stream[s].live && (contains(stream[s].first,next_page) || contains(stream[s].first^1,next_page))) {
                selected=(int)s; return;
            }
        }
        int victim=-1;
        for (unsigned s=0;s<Streams;++s) {
            if (pending>=0 && (unsigned)pending/2==s) continue;
            if (victim<0 || !stream[s].live ||
                    (stream[victim].live && stream[s].used<stream[victim].used))
                victim=(int)s;
        }
        if (victim<0) return;
        selected=victim;
        Stream &st=stream[victim]; st.first=(unsigned)victim*2;
        st.used=clock; st.live=true;
        configure(st.first,next_page); configure(st.first^1,next_page+Window);
    }
    int request() {
        if (pending>=0 || selected<0) return -1;
        unsigned first=stream[selected].first;
        for (unsigned k=0;k<2;++k) {
            unsigned i=first^k;
            if (slot[i].pages && slot[i].state==Empty) {
                slot[i].state=Loading; pending=(int)i; return pending;
            }
        }
        for (unsigned s=0;s<Streams;++s) {
            if ((int)s==selected || !stream[s].live) continue;
            unsigned other_first=stream[s].first;
            for (unsigned k=0;k<2;++k) {
                unsigned i=other_first^k;
                if (slot[i].pages && slot[i].state==Empty) {
                    selected=(int)s;
                    slot[i].state=Loading; pending=(int)i; return pending;
                }
            }
        }
        return -1;
    }
    void complete(bool success) {
        if (pending<0) return;
        slot[pending].state=success ? Ready : Failed; pending=-1;
    }
};
#endif
