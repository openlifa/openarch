// Programs without rights: one source for every machine. What it prints is the same on all of them.
//
// The kernel makes a space that it is in itself, at the addresses it has, and maps a program's code and one page of
// data above it. The program is a function of this file that touches nothing but its argument and its stack.
import mcpplibs.openarch;

#include "machine.h"

extern "C" unsigned char __stack_top[];

// A compiler may ask for these whatever is written, and there is no C library.
extern "C" void* memset(void* to, int value, decltype(sizeof 0) size) {
    for (decltype(size) at = 0; at < size; ++at) static_cast<volatile unsigned char*>(to)[at] = static_cast<unsigned char>(value);
    return to;
}
extern "C" void* memcpy(void* to, const void* from, decltype(sizeof 0) size) {
    for (decltype(size) at = 0; at < size; ++at)
        static_cast<volatile unsigned char*>(to)[at] = static_cast<const unsigned char*>(from)[at];
    return to;
}

namespace {

constexpr arch_u64 kPage = 4096;
constexpr arch_u64 kCode = 0x20'0000'0000;   // a program's code lies so much above where the kernel has it
constexpr arch_u64 kData = 0x30'0000'0000;   // its data, with the stack at the end
constexpr arch_u64 kGates = kData + kPage;   // and what it asks by

enum Mode : long { kAsks, kSpins, kWrites, kRuns };
enum Number : arch_u32 { kFirst = 7, kSecond, kFloats, kKept, kTouched, kPresent = 0x12345678 };

// What a program finds at the beginning of its data.
struct Data {
    long mode, own;
    Ask ask[2];
    volatile long count;
    const volatile long* forbidden;
};

[[gnu::section(".text.program"), gnu::aligned(4096), gnu::noinline]] void program(Data* data) {
    if (data->mode == kSpins)
        for (;;) data->count = data->count + 1;
    if (data->mode == kWrites) {
        data->count = data->own;
        for (;;) data->ask[1](data->count, 0, 0, 0, 0, 0);
    }
    if (data->mode == kRuns) reinterpret_cast<void (*)()>(data)();
    // What a compiler places at a multiple of 16 lies there only if the stack is as a call leaves it; and it would take
    // that for granted, so it is not told whose address this is.
    alignas(16) volatile long first = 1;
    unsigned long place = reinterpret_cast<unsigned long>(&first);
    asm volatile("" : "+r"(place));
    const long answer = data->ask[0](place % 16 ? 0 : first, 2, 3, 4, 5, 6);
    data->ask[0](answer, 0, 0, 0, 0, 0);
    data->ask[0](program_keeps(data->ask[0], 4711), 0, 0, 0, 0, 0);
    data->ask[0](*data->forbidden, 0, 0, 0, 0, 0);
}

constexpr int kTables = 64;
alignas(kPage) arch_u64 g_tables[kTables][512];
int g_tables_used = 0;
alignas(kPage) unsigned char g_data[2][kPage];
alignas(kPage) unsigned char g_gates[kPage];
alignas(64) unsigned char g_state[2][2048];
alignas(16) unsigned char g_processor[16384];
volatile long g_secret = 42;
int g_failed = 0;

arch_u64* table() {
    if (g_tables_used == kTables) {
        machine::print("no table is left\n");
        machine::poweroff(1);
    }
    return g_tables[g_tables_used++];
}
arch_u64 address(const volatile void* of) { return reinterpret_cast<arch_u64>(of); }

void map(arch_u64* tables, arch_u64 at, arch_u64 physical, arch::perm perm, arch::memory_type type, bool user) {
    for (int level = arch::space_levels() - 1; level > 0; --level) {
        arch_u64& entry = tables[at >> (12 + 9 * level) & 511];
        if (!arch::is_valid({entry})) entry = arch::make_table(address(table())).bits;
        tables = reinterpret_cast<arch_u64*>(arch::phys_of({entry}));
    }
    tables[at / kPage & 511] = arch::make_leaf(physical, perm, type, user).bits;
}

// A space the kernel is in, and nobody else may see that.
arch_u64* space() {
    arch_u64* const root = table();
    for (arch_u64 at = machine::begin; at < address(__stack_top); at += kPage)
        map(root, at, at, arch::perm::read_write_exec, arch::memory_type::normal, false);
    for (const arch_u64* device = machine::devices; *device; ++device)
        map(root, *device, *device, arch::perm::read_write, arch::memory_type::device, false);
    return root;
}

arch_u64* space_of_program(int which, Mode mode, long own) {
    arch_u64* const root = space();
    const arch_u64 codes[] = {address(reinterpret_cast<void*>(&program)), address(reinterpret_cast<void*>(&program_keeps))};
    for (const arch_u64 code : codes)
        for (arch_u64 at = code / kPage * kPage; at < code + 1024; at += kPage)
            map(root, kCode + at, at, arch::perm::read_exec, arch::memory_type::normal, true);
    unsigned char* const page = g_data[which];
    map(root, kData, address(page), arch::perm::read_write, arch::memory_type::normal, true);
    map(root, kGates, address(g_gates), arch::perm::read_exec, arch::memory_type::normal, true);
    Data& data = *reinterpret_cast<Data*>(page);
    data = {mode, own, {reinterpret_cast<Ask>(kGates), reinterpret_cast<Ask>(kGates + 32)}, 0, &g_secret};
    arch::init_user(g_state[which], kCode + address(reinterpret_cast<void*>(&program)), kData + kPage, kData);
    return root;
}

void said(const char* what, bool held) {
    machine::print("program: ");
    machine::print(what);
    machine::print(held ? "\n" : " -- FAILED\n");
    if (!held) ++g_failed;
}

// Goes on with it; whether it asked for this, with this.
bool asks(int which, arch_u32 number, long first) {
    arch::trap_frame why{};
    arch::run_user(g_state[which], why);
    return arch::kind_of(why) == arch::trap_kind::call
        && arch::get(g_state[which], arch::user_register::number) == number
        && static_cast<long>(arch::argument(g_state[which], 0)) == first;
}

volatile int g_interrupts = 0;
bool g_turns = false;
arch::context g_first, g_other;
alignas(16) unsigned char g_other_stack[4096];
// It is interrupted itself, and then the first goes on, which an interrupt took out of its work.
void other(void*) {
    machine::interrupt_soon();
    arch::rest();
    arch::context_switch(g_other, g_first);
}

void on_trap(arch::trap_frame* frame) {
    if (arch::kind_of(*frame) == arch::trap_kind::interrupt) {
        machine::interrupt_taken();
        g_interrupts = g_interrupts + 1;
        if (g_turns) {
            g_turns = false;
            arch::trap_switch(frame, g_first, g_other);
        }
        return;
    }
    machine::print("the kernel trapped, by a cause of kind ");
    machine::print_int(frame->kind);
    machine::print("\n");
    machine::poweroff(1);
}

}  // namespace

extern "C" int probe_main() {
    arch::enable_interrupts(false);
    arch::set_handler(&on_trap);
    arch::enable_user(g_processor);
    arch::install_memory_attributes();
    arch::write_gate(g_gates, kPresent);
    arch::write_gate(g_gates + 32, kTouched);
    arch_u64* const first = space_of_program(0, kAsks, 0);
    arch::use_space(address(first));
    said("its kernel is in a space", arch::current_space() == address(first)
         && arch::user_processor_bytes() <= sizeof g_processor && arch::user_bytes() <= sizeof g_state[0]);

    machine::interrupt_soon();
    arch::rest();
    said("its kernel rests until there is an interrupt", g_interrupts == 1 && !arch::interrupts_enabled());
    machine::interrupt_soon();
    for (int turn = 0; turn < 100'000'000 && g_interrupts == 1; ++turn) arch::take_interrupts();
    said("and takes one in the midst of its work", g_interrupts == 2 && !arch::interrupts_enabled());
    arch::context_init(g_other, other, nullptr, g_other_stack + sizeof g_other_stack);
    g_turns = true;
    machine::interrupt_soon();
    arch::rest();
    said("an interrupt has another go on, and the first has its rights after it", g_interrupts == 4 && !arch::interrupts_enabled());

    bool held = asks(0, kPresent, 1);
    for (int at = 1; at < 6; ++at) held = held && arch::argument(g_state[0], at) == static_cast<arch_u64>(at + 1);
    said("asks, with six arguments", held);
    arch::set(g_state[0], arch::user_register::result, 1007);
    said("is answered, and goes on with that", asks(0, kPresent, 1007));
    held = asks(0, kPresent, 4711);   // what it keeps is an argument here as well
    machine::spoil_floats();
    arch::set(g_state[0], arch::user_register::result, 0);
    said("keeps its floating-point registers", asks(0, kPresent, 4711) && held);

    arch::trap_frame why{};
    arch::run_user(g_state[0], why);
    said("may not read what is the kernel's", arch::kind_of(why) == arch::trap_kind::page_fault
         && why.addr == address(&g_secret));

    arch::use_space(address(space_of_program(0, kRuns, 0)));
    arch::run_user(g_state[0], why);
    said("may not run what is its data", arch::kind_of(why) == arch::trap_kind::page_fault && why.pc == kData);

    const auto& data = reinterpret_cast<const Data&>(g_data[0]);
    arch::use_space(address(space_of_program(0, kSpins, 0)));
    long before = -1;
    held = true;
    for (int round = 0; round < 3; ++round) {
        machine::interrupt_soon();
        arch::run_user(g_state[0], why);
        held = held && arch::kind_of(why) == arch::trap_kind::interrupt && data.count > before
            && !arch::interrupts_enabled();
        before = data.count;
        machine::interrupt_taken();
    }
    said("is interrupted, and goes on", held);

    arch_u64* const one = space_of_program(0, kWrites, 100);
    arch_u64* const two = space_of_program(1, kWrites, 200);
    arch::use_space(address(one));
    held = asks(0, kTouched, 100);
    arch::use_space(address(two));
    held = held && asks(1, kTouched, 200);
    arch::use_space(address(one));
    held = held && asks(0, kTouched, 100);
    said("has its own at an address another has as well", held);
    map(one, kData, address(g_data[1]), arch::perm::read_write, arch::memory_type::normal, true);
    arch::forget(kData);
    said("finds what is mapped there later", asks(0, kTouched, 200));

    machine::print(g_failed ? "programs FAILED\n" : "programs ok\n");
    return g_failed;
}
