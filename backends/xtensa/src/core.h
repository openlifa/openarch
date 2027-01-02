// What was decided as the core was made, and the registers of it that more than one file here uses.
// Espressif's LX6 and LX7 have the same lines at the same levels (`core-isa.h` of each).
#ifndef OPENARCH_XTENSA_CORE_H
#define OPENARCH_XTENSA_CORE_H

#include <openarch/types.h>

namespace xtensa {

// The highest level at which a function may run: an exception masks it and all below it.
inline constexpr unsigned kHighest = 3;
inline constexpr arch_u32 kLinesOf[] = {0x000637ff, 0x00380000, 0x28c08800, 0x53000000,
                                        0x84010000, 0,          0x00004000};  // of level 1, 2, ...
// Lines the processor itself remembers until it is told: those that are told by an edge, and those
// that software raises.
inline constexpr arch_u32 kRemembered = 0x50400400 | 0x20000080;
inline constexpr unsigned kCycleLine = 6;  // of CCOMPARE0

inline arch_u32 lines_enabled() {
    arch_u32 lines;
    asm volatile("rsr.intenable %0" : "=a"(lines));
    return lines;
}
inline void enable_lines(arch_u32 lines) {
    asm volatile("wsr.intenable %0\n\trsync" : : "a"(lines) : "memory");
}
inline arch_u32 lines_waiting() {
    arch_u32 lines;
    asm volatile("rsr.interrupt %0" : "=a"(lines));
    return lines;
}

// No interrupt is taken as long as one lives.
class Quiet {
public:
    Quiet() {
        asm volatile("rsil %0, 3" : "=a"(was_) : : "memory");
    }
    ~Quiet() {
        asm volatile("wsr.ps %0\n\trsync" : : "a"(was_) : "memory");
    }
    Quiet(const Quiet&) = delete;
private:
    arch_u32 was_;
};

// The interrupt of the cycle count came: true where it is the one that was asked for, which is over
// then; false where it was only on the way to it. Nobody is asked until there was an alarm, so that a
// program without one has nothing of it.
extern bool (*g_cycle_alarm_came)();

// So many interrupts the handler has had.
extern arch_u32 g_handled;

}  // namespace xtensa

#endif
