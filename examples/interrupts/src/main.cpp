// What `openarch:lines' says, each in a case of its own; and that no interrupt is slept through.
import mcpplibs.openarch;

#include "../../switch/src/machine.h"
#include "raise.h"

namespace {

volatile unsigned g_taken, g_line;

void takes(arch::trap_frame* frame) {
    if (arch::kind_of(*frame) != arch::trap_kind::interrupt) {
        machine::print("a fault\n");
        machine::poweroff(1);
    }
    g_line = arch::line_of(*frame);
    g_taken = g_taken + 1;
    machine::lower();
}

// It is taken as soon as it may be, once, at the line that was raised.
bool is_taken() {
    g_taken = 0;
    machine::raise();
    const bool is_early = g_taken != 0;
    arch::take_interrupts();
    return !is_early && g_taken == 1 && g_line == machine::kRaised;
}
bool is_refused() {
    const unsigned line = machine::kRaised;
    return !arch::enable_line(line, 0) && !arch::enable_line(line, arch::highest_level() + 1) &&
           !arch::enable_line(1000, 1) && arch::level_of(1000) == 0;
}
bool is_off() {
    arch::disable_line(machine::kRaised);
    g_taken = 0;
    machine::raise();
    arch::take_interrupts();
    machine::lower();
    return g_taken == 0 && arch::enable_line(machine::kRaised, 1);
}
// One that is there already ends a rest, and the handler has had it before that.
bool ends_rest() {
    g_taken = 0;
    machine::raise();
    arch::rest();
    return g_taken == 1 && !arch::interrupts_enabled();
}
bool is_on_at_once() {
    g_taken = 0;
    machine::raise();
    arch::enable_interrupts(true);
    const bool was = g_taken == 1 && arch::interrupts_enabled();
    arch::enable_interrupts(false);
    return was;
}

}  // namespace

extern "C" int probe_main() {
    arch::enable_interrupts(false);
    arch::set_handler(takes);
    if (arch::level_of(machine::kRaised) != 1 || !arch::enable_line(machine::kRaised, 1))
        return 1;
    static constexpr struct {
        const char* name;
        bool (*holds)();
    } kCases[] = {
        {"lines: one that is raised is taken once, and its number told\n", is_taken},
        {"lines: what the machine does not have is refused\n", is_refused},
        {"lines: one that is off is not taken\n", is_off},
        {"lines: an interrupt that was there ends a rest\n", ends_rest},
        {"lines: it is taken as interrupts are allowed\n", is_on_at_once},
    };
    int number = 0;
    for (const auto& [name, holds] : kCases) {
        ++number;
        if (!holds()) {
            machine::print("does not hold: ");
            machine::print(name);
            return number;
        }
        machine::print(name);
    }
    machine::print("lines ok\n");
    return machine::cycles_hold() ? 0 : 100;
}
