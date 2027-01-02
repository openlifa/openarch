// openarch.trap and openarch.lines — the Xtensa backend: what came, whom it is said to, and which
// context goes on.
#include <openarch/abi.h>

#include "core.h"

extern "C" {
extern const arch_u32 openarch_xtensa_vectors[];
}

namespace xtensa {

arch_u32 g_handled;
bool (*g_cycle_alarm_came)();

}  // namespace xtensa

namespace {

using namespace xtensa;

constexpr arch_u32 kInterrupt = 4;    // EXCCAUSE of level 1, and trap.S says it of those above
constexpr arch_u32 kBreakpoint = 64;  // of trap.S: it comes at a level of its own

arch_trap_handler_fn g_handler = nullptr;
// What `arch_trap_switch' asked for. It is done as the trap ends: then what was interrupted is this
// stack, and the six registers a switch keeps are as they were.
void* g_from = nullptr;
void* g_to = nullptr;

arch_trap_kind kind_of(arch_u32 cause) {
    // An instruction that is none, or is not for this state.
    constexpr arch_u32 kIllegal = 1u << 0 | 1u << 8;
    // Nothing may be fetched there, loaded, or stored.
    constexpr arch_u32 kNotThere = 1u << 20 | 1u << 28 | 1u << 29;
    const auto is_of = [cause](arch_u32 causes) { return cause < 32 && (causes >> cause & 1); };
    return cause == kBreakpoint ? ARCH_TRAP_BREAKPOINT
           : is_of(kIllegal)    ? ARCH_TRAP_ILLEGAL
           : cause == 9         ? ARCH_TRAP_UNALIGNED
           : is_of(kNotThere)   ? ARCH_TRAP_PAGE_FAULT
                                : ARCH_TRAP_OTHER;
}
// Instruction memory is read by whole words. The low four bits of the first byte say how long an
// instruction is.
arch_u32 length_at(arch_u32 place) {
    const arch_u32 word = *reinterpret_cast<const volatile arch_u32*>(place & ~3u);
    const arch_u32 first = word >> (place & 3) * 8 & 15;
    return first < 8 ? 3 : first < 14 ? 2 : 4;
}

// The line of the highest level that waits. False where none does, or the handler is not to hear
// of it.
bool is_interrupt_for(arch_trap_frame& frame) {
    const arch_u32 waiting = lines_waiting() & lines_enabled();
    arch_u32 lines = waiting & kLinesOf[2];
    static_assert(kHighest == 3);
    if (!lines)
        lines = waiting & kLinesOf[1];
    if (!lines)
        lines = waiting & kLinesOf[0];
    if (!lines)
        return false;
    unsigned zeros;  // before the first one
    asm("nsau %0, %1" : "=a"(zeros) : "a"(lines));
    const unsigned line = 31 - zeros;
    frame.cause = line;
    // One that comes again while this one is dealt with is remembered again.
    if (kRemembered >> line & 1)
        asm volatile("wsr.intclear %0" : : "a"(1u << line));
    return line != kCycleLine || !g_cycle_alarm_came || g_cycle_alarm_came();
}

}  // namespace

extern "C" {

[[gnu::used]] void arch_trap_dispatch(arch_trap_frame* frame, arch_u32 cause) {
    static_assert(sizeof(arch_trap_frame) == 32 && alignof(arch_trap_frame) <= 8,
                  "trap.S has room for so much");
    const arch_u32 place = reinterpret_cast<const arch_u32*>(frame)[0];
    frame->pc = place;
    frame->addr = 0;
    frame->cause = cause;
    frame->instr_len = 0;
    if (cause == kInterrupt) {
        frame->kind = ARCH_TRAP_INTERRUPT;
        if (!is_interrupt_for(*frame))
            return;
        g_handled = g_handled + 1;
    } else {
        frame->kind = kind_of(cause);
        if (frame->kind != ARCH_TRAP_PAGE_FAULT && frame->kind != ARCH_TRAP_OTHER)
            frame->instr_len = length_at(place);
        if (frame->kind != ARCH_TRAP_BREAKPOINT && frame->kind != ARCH_TRAP_ILLEGAL) {
            arch_u32 address;
            asm volatile("rsr.excvaddr %0" : "=a"(address));
            frame->addr = address;
        }
    }
    if (g_handler)
        g_handler(frame);
    if (void* const to = g_to) {
        void* const from = g_from;
        g_from = g_to = nullptr;
        arch_context_switch(from, to);
    }
}

void arch_trap_switch(arch_trap_frame*, void* from, void* to) {
    if (!g_to)
        g_from = from;
    g_to = to;
}

arch_trap_handler_fn arch_trap_set_handler(arch_trap_handler_fn handler) {
    const arch_trap_handler_fn before = g_handler;
    g_handler = handler;
    asm volatile("wsr.vecbase %0\n\trsync" : : "a"(openarch_xtensa_vectors) : "memory");
    return before;
}

void arch_trap_enable_interrupts(int on) {
    if (on)
        asm volatile("rsil a8, 0\n\trsync" : : : "a8", "memory");
    else
        asm volatile("rsil a8, 3" : : : "a8", "memory");
}
int arch_trap_interrupts_enabled(void) {
    arch_u32 state;
    asm volatile("rsr.ps %0" : "=a"(state));
    return (state & 15) == 0;
}

int arch_line_enable(arch_u32 line, arch_u32 level) {
    if (level == 0 || level > kHighest || level != arch_line_level(line))
        return 0;
    const Quiet quiet;
    enable_lines(lines_enabled() | 1u << line);
    return 1;
}
void arch_line_disable(arch_u32 line) {
    const Quiet quiet;
    if (line < 32)
        enable_lines(lines_enabled() & ~(1u << line));
}
arch_u32 arch_line_level(arch_u32 line) {
    for (arch_u32 level = 0; line < 32 && level < sizeof kLinesOf / sizeof *kLinesOf; ++level)
        if (kLinesOf[level] >> line & 1)
            return level + 1;
    return 0;
}
arch_u32 arch_line_highest(void) {
    return kHighest;
}

}  // extern "C"
