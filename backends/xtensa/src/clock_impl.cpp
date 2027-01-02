// openarch.clock — the Xtensa backend: CCOUNT, 32 bits of the processor's cycles, and CCOMPARE0, which
// interrupts as the two are the same and at no other moment.
#include <openarch/abi.h>

#include "core.h"

namespace {

using namespace xtensa;

arch_u64 g_last;              // the count as it was read last
arch_u64 g_alarm = ~arch_u64{0};

arch_u32 count() {
    arch_u32 now;
    asm volatile("rsr.ccount %0" : "=a"(now));
    return now;
}
void interrupt_at(arch_u32 at) {
    asm volatile("wsr.ccompare0 %0\n\tesync" : : "a"(at));  // what waited of it is over as well
}

// The count of 64 bits; no interrupt is taken meanwhile.
arch_u64 read() {
    const arch_u32 now = count();
    g_last += now - static_cast<arch_u32>(g_last);
    return g_last;
}

// An interrupt is to come at the alarm; where that is further than half of what the register holds,
// on the way to it.
void arm() {
    constexpr arch_u64 kFar = 1u << 31;
    for (arch_u32 soon = 16;; soon *= 2) {
        const arch_u64 now = read();
        const arch_u32 from = static_cast<arch_u32>(now);
        const arch_u64 left = g_alarm > now ? g_alarm - now : 0;
        const arch_u32 at = from + (left < soon ? soon : static_cast<arch_u32>(left < kFar ? left : kFar));
        interrupt_at(at);
        // The count may have passed it before it was written. Then it would come a whole turn later.
        if (static_cast<arch_u32>(count() - from) < at - from || lines_waiting() >> kCycleLine & 1)
            return;
    }
}

bool alarm_came() {
    if (g_alarm > read()) {
        arm();
        return false;
    }
    g_alarm = ~arch_u64{0};
    enable_lines(lines_enabled() & ~(1u << kCycleLine));
    return true;
}

}  // namespace

extern "C" {

arch_u64 arch_clock_cycles(void) {
    const Quiet quiet;
    return read();
}
void arch_clock_cycle_alarm(arch_u64 at) {
    const Quiet quiet;
    g_alarm = at;
    g_cycle_alarm_came = alarm_came;
    arch_u32 lines = lines_enabled() & ~(1u << kCycleLine);
    if (at != ~arch_u64{0}) {
        arm();
        lines |= 1u << kCycleLine;
    }
    enable_lines(lines);
}
arch_u32 arch_clock_cycle_line(void) {
    return kCycleLine;
}

}  // extern "C"
