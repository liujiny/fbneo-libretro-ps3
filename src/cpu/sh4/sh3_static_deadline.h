#ifndef SH3_STATIC_DEADLINE_H
#define SH3_STATIC_DEADLINE_H
#include <stdint.h>

/* Cap cached event searches before the native signed multiply could overflow. */
static inline int sh3_static_timer_horizon(int ratio)
{
    if (ratio <= 0) return 0;
    const unsigned r = (unsigned)ratio;
    if (r <= 0x7fffffffu / 20480u) return 20480;
    if (r <= 0x7fffffffu / 16384u) return 16384;
    if (r <= 0x7fffffffu / 4096u) return 4096;
    return 0;
}

/* Conservative event-free cycle allowance. Exclude the event's own cycle:
 * that instruction and interrupt sampling remain owned by the native runner.
 * Overdue/overflow states are deliberately returned to the native runner. */
static int sh3_static_timer_allowance(int limit, int running,
    uint32_t current, uint32_t trigger, uint32_t remainder,
    int prescaler, int ratio)
{
    if (limit <= 0 || prescaler <= 0 || ratio <= 0 ||
        remainder >= (uint32_t)prescaler) return 0;
    uint64_t safe = (0xffffffffULL - remainder) / (unsigned)ratio;
    // run_prescale multiplies two signed ints before adding to the counter.
    const uint64_t product_limit = 0x7fffffffULL / (unsigned)ratio;
    if (safe > product_limit) safe = product_limit;
    if (running) {
        if (current >= trigger) return 0;
        const uint64_t distance =
            (uint64_t)(trigger - current) * (unsigned)prescaler - remainder;
        const uint64_t before_event = (distance - 1) / (unsigned)ratio;
        if (safe > before_event) safe = before_event;
    }
    return safe < (uint64_t)limit ? (int)safe : limit;
}

static int sh3_static_direct_timer_allowance(int limit, int running,
    uint32_t current, uint32_t trigger)
{
    if (!running) return limit;
    if (current >= trigger) return 0;
    const uint32_t before_event = trigger - current - 1;
    return before_event < (uint32_t)limit ? (int)before_event : limit;
}

/* Boolean form for a fixed, short trace. Avoid divisions when the caller
 * only needs to know whether the entire trace precedes the next event. */
static bool sh3_static_timer_quiet(int cycles, int running,
    uint32_t current, uint32_t trigger, uint32_t remainder,
    int prescaler, int ratio)
{
    if (cycles <= 0 || prescaler <= 0 || ratio <= 0 ||
        remainder >= (uint32_t)prescaler) return false;
    const uint64_t increment = (uint64_t)(unsigned)cycles * (unsigned)ratio;
    const uint64_t end = remainder + increment;
    if (increment > 0x7fffffffULL || end > 0xffffffffULL) return false;
    if (!running) return true;
    if (current >= trigger) return false;
    return end < (uint64_t)(trigger - current) * (unsigned)prescaler;
}
#endif
