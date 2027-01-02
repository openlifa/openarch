// What `openarch:cycles' says, and that an interrupt at any cycle of a computation changes nothing of it.
import mcpplibs.openarch;

#include "../../switch/src/machine.h"
#include "raise.h"

using Count = unsigned long long;

namespace {

volatile unsigned g_times, g_lines[4];
volatile Count g_at;

unsigned computes(unsigned seed);
bool g_places[256];  // of `computes', by their bytes

// A handler that uses what the computation below uses: the shift amount, a loop, a compare and exchange.
void disturbs() {
    static unsigned word;
    asm volatile(R"(
        ssr     %0
        loop    %0, 1f
        nop
    1:  nop
        wsr.scompare1 %0
        mov     a8, %0
        s32c1i  a8, %1, 0
    )" : : "a"(3), "a"(&word) : "a8", "memory");
}

void takes(arch::trap_frame* frame) {
    disturbs();
    if (arch::kind_of(*frame) != arch::trap_kind::interrupt) {
        machine::print("a fault of cause "), machine::print_int(static_cast<int>(frame->cause));
        machine::print("\n"), machine::poweroff(1);
    }
    g_at = arch::cycles();
    if (const auto place = static_cast<unsigned>(frame->pc) - reinterpret_cast<unsigned>(computes); place < sizeof g_places)
        g_places[place] = true;
    if (g_times < 4)
        g_lines[g_times] = arch::line_of(*frame);
    g_times = g_times + 1;
}
// As if so many cycles had passed.
void pass(unsigned cycles) {
    unsigned now;
    asm volatile("rsr.ccount %0\n\tadd %0, %0, %1\n\twsr.ccount %0\n\tesync" : "=&a"(now) : "a"(cycles));
}
void wait(unsigned cycles) {
    for (const Count begin = arch::cycles(); arch::cycles() - begin < cycles;) {}
}

// It came, and came once. In an emulator the cycles go on while nothing is run.
bool came() {
    for (const Count begin = arch::cycles(); !g_times && arch::cycles() - begin < 1'000'000;) {}
    wait(1000);
    return g_times == 1;
}

// An alarm that lies behind, at, or ahead of the present by any number of cycles comes, and once.
bool comes_once() {
    arch::enable_interrupts(true);
    unsigned least = ~0u, most = 0;
    for (int ahead = -200; ahead < 400; ++ahead) {
        g_times = 0;
        const Count at = arch::cycles() + static_cast<Count>(static_cast<long long>(ahead));
        arch::cycle_alarm(at);
        if (!came() || g_lines[0] != arch::cycle_line() || g_at < at)
            return false;
    }
    for (int time = 0; time < 200; ++time) {
        g_times = 0;
        const Count at = arch::cycles() + 5000 + time;
        arch::cycle_alarm(at);
        if (!came())
            return false;
        const unsigned late = static_cast<unsigned>(g_at - at);
        least = late < least ? late : least, most = late > most ? late : most;
    }
    machine::print("cycles: read in the handler "), machine::print_int(static_cast<int>(least));
    machine::print(" to "), machine::print_int(static_cast<int>(most)), machine::print(" later\n");
    return true;
}
// One that was asked for and then not any more does not come; nor the first of two.
bool is_given_up() {
    g_times = 0;
    arch::cycle_alarm(arch::cycles() + 100'000);
    arch::cycle_alarm(arch::no_alarm);
    wait(200'000);
    const bool none = g_times == 0;
    arch::cycle_alarm(arch::cycles() + 100'000);
    const Count at = arch::cycles() + 300'000;
    arch::cycle_alarm(at);
    return came() && none && g_at >= at;
}
// The machine counts to 2^32. The count goes on beyond, and an alarm that is further comes in its
// turn and not before, which a rest does not end for either.
bool goes_on() {
    Count before = arch::cycles();
    for (int turn = 0; turn < 8; ++turn) {
        pass(0x7fff0000);
        const Count now = arch::cycles();
        if (now - before < 0x7fff0000 || now - before > 0x80000000)
            return false;
        before = now;
    }
    arch::enable_interrupts(false);
    g_times = 0;
    const Count at = arch::cycles() + 5 * (Count{1} << 31) + 12345;
    arch::cycle_alarm(at);
    while (arch::cycles() + 0x7fff0000 < at) {
        pass(0x7ffe0000);
        arch::take_interrupts();
        if (g_times)
            return false;
    }
    const unsigned left = static_cast<unsigned>(at - arch::cycles());
    if (left > 100'000)
        pass(left - 90'000);
    arch::rest();
    return g_times == 1 && g_at >= at && g_at < at + 100'000;
}
// Of two that wait the one of the higher level is first, and each comes.
bool is_in_order() {
    constexpr unsigned kHigh = 29, kLow = 7;  // both raised by software, of level 3 and 1
    if (arch::level_of(kHigh) != 3 || !arch::enable_line(kHigh, 3) || arch::enable_line(24, 4))
        return false;
    g_times = 0;
    asm volatile("wsr.intset %0\n\trsync" : : "a"(1u << kHigh | 1u << kLow));
    arch::take_interrupts();
    arch::take_interrupts();
    arch::disable_line(kHigh);
    return g_times == 2 && g_lines[0] == kHigh && g_lines[1] == kLow;
}

// A computation that keeps the shift amount, a loop of the processor's own and a compare and exchange
// under way, with an interrupt at each of its cycles.
[[gnu::noinline]] unsigned computes(unsigned seed) {
    static unsigned word;
    word = seed;
    unsigned all = seed, count = 7;
    asm volatile(R"(
        ssr     %1
        loop    %1, 1f
        src     a8, %0, %0
        addi    a8, a8, 77
        xor     %0, %0, a8
    1:  nop
    )" : "+a"(all) : "a"(count) : "a8", "memory");
    for (unsigned time = 0; time < 5; ++time) {
        unsigned expected = word;
        asm volatile(R"(
        wsr.scompare1 %0
        mov     a8, %2
        s32c1i  a8, %1, 0
        mov     %0, a8
        )" : "+a"(expected) : "a"(&word), "a"(expected * 31 + time) : "a8", "memory");
        all += expected * 3 + word;
    }
    return all ^ word;
}
bool is_unchanged() {
    arch::enable_interrupts(false);
    arch::cycle_alarm(arch::no_alarm);
    const unsigned right = computes(12345);
    arch::enable_interrupts(true);
    for (unsigned ahead = 0; ahead < 3000; ++ahead) {
        g_times = 0;
        arch::cycle_alarm(arch::cycles() + 300 + ahead);
        while (!g_times)
            if (computes(12345) != right)
                return false;
        if (!came())
            return false;
    }
    unsigned places = 0;
    for (const bool was : g_places)
        places += was;
    machine::print("cycles: taken at "), machine::print_int(static_cast<int>(places));
    machine::print(" places of a computation\n");
    return places > 1;  // an emulator takes one only between the blocks it makes
}

}  // namespace

bool machine::cycles_hold() {
    arch::set_handler(takes);
    static constexpr struct {
        const char* name;
        bool (*holds)();
    } kCases[] = {
        {"cycles: an alarm comes once, wherever it is\n", comes_once},
        {"cycles: an alarm that is given up does not come\n", is_given_up},
        {"cycles: they go on beyond what the machine counts to\n", goes_on},
        {"cycles: the higher level is first\n", is_in_order},
        {"cycles: an interrupt at any of them changes no computation\n", is_unchanged},
    };
    for (const auto& [name, holds] : kCases) {
        if (!holds()) {
            machine::print("does not hold: "), machine::print(name);
            return false;
        }
        machine::print(name);
    }
    machine::print("cycles ok\n");
    return true;
}
