// Programs without rights: the segments and the task state a processor needs for them, and a
// program's registers.
#include <openarch/abi.h>

#include "gates.h"

namespace {

constexpr arch_u32 kFsBase = 0xC0000100u;

inline arch_u64 rdmsr(arch_u32 number) noexcept {
    arch_u32 low, high;
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(number));
    return static_cast<arch_u64>(high) << 32 | low;
}
inline void wrmsr(arch_u32 number, arch_u64 value) noexcept {
    asm volatile("wrmsr" ::"c"(number), "a"(static_cast<arch_u32>(value)),
                 "d"(static_cast<arch_u32>(value >> 32)));
}

// Selectors: the kernel's two, the program's two, and the task state's.
constexpr arch_u32 kCode = 0x08, kData = 0x10, kUserData = 0x18 | 3, kUserCode = 0x20 | 3,
                   kTask = 0x28;

struct [[gnu::packed]] TaskState {
    arch_u32 reserved0;
    arch_u64 stacks[3];   // where a trap from less rights finds one
    arch_u64 reserved1;
    arch_u64 others[7];   // and one that asks for a stack of its own (`kFaultStack`)
    arch_u64 reserved2;
    arch_u32 ports;       // behind the end: no port is a program's
};
static_assert(sizeof(TaskState) == 104);

struct Processor {
    alignas(16) arch_u64 segments[7];
    alignas(16) TaskState task;
    alignas(16) unsigned char faults[8192];
};

struct [[gnu::packed]] Table {
    unsigned short last;
    arch_u64 at;
};

struct Registers {
    arch_u64 rax, rbx, rcx, rdx, rsi, rdi, rbp, r8, r9, r10, r11, r12, r13, r14, r15;
    arch_u64 rip, cs, rflags, rsp, ss, vector, error;
    arch_u64 tls;
    unsigned char unused[512 - 23 * 8];
    unsigned char floats[512];
};
static_assert(__builtin_offsetof(Registers, rip) == 15 * 8 && __builtin_offsetof(Registers, error) == 21 * 8);
static_assert(__builtin_offsetof(Registers, floats) == 512 && sizeof(Registers) == 1024,
              "user.S has these places");

arch_u64* place(Registers& state, int which) noexcept {
    switch (which) {
        case ARCH_USER_PC: return &state.rip;
        case ARCH_USER_STACK: return &state.rsp;
        case ARCH_USER_TLS: return &state.tls;
        case ARCH_USER_NUMBER:
        case ARCH_USER_RESULT: return &state.rax;
        case ARCH_USER_ARGUMENT: return &state.rdi;
        case ARCH_USER_ARGUMENT + 1: return &state.rsi;
        case ARCH_USER_ARGUMENT + 2: return &state.rdx;
        case ARCH_USER_ARGUMENT + 3: return &state.rcx;
        case ARCH_USER_ARGUMENT + 4: return &state.r8;
        case ARCH_USER_ARGUMENT + 5: return &state.r9;
        default: return nullptr;
    }
}

// The present processor's, which begins with its segments.
Processor& present() noexcept {
    Table segments;
    asm volatile("sgdt %0" : "=m"(segments));
    return *reinterpret_cast<Processor*>(segments.at);
}

}  // namespace

extern "C" {

void arch_user_enter(Registers* state, arch_u64* stack);

arch_uptr arch_user_processor_bytes(void) { return sizeof(Processor); }

void arch_user_enable(void* memory) {
    auto& own = *static_cast<Processor*>(memory);
    for (arch_uptr at = 0; at < sizeof own; ++at) static_cast<unsigned char*>(memory)[at] = 0;
    const auto task = reinterpret_cast<arch_u64>(&own.task);
    own.segments[kCode / 8]     = 0x00AF9B000000FFFFull;
    own.segments[kData / 8]     = 0x00CF93000000FFFFull;
    own.segments[kUserData / 8] = 0x00CFF3000000FFFFull;
    own.segments[kUserCode / 8] = 0x00AFFB000000FFFFull;
    own.segments[kTask / 8]     = (sizeof(TaskState) - 1) | (task & 0xFFFFFF) << 16
                                | 0x89ull << 40 | (task >> 24 & 0xFF) << 56;
    own.segments[kTask / 8 + 1] = task >> 32;
    own.task.others[kFaultStack - 1] = reinterpret_cast<arch_u64>(own.faults + sizeof own.faults);
    own.task.ports = static_cast<arch_u32>(sizeof(TaskState)) << 16;
    const Table segments{sizeof own.segments - 1, reinterpret_cast<arch_u64>(own.segments)};
    // `fs` and `gs` are left: their bases are the kernel's (cpu_impl.cpp), and to load them is to lose those.
    asm volatile("lgdt %0\n\t"
                 "pushq %1\n\tleaq 1f(%%rip), %%rax\n\tpushq %%rax\n\tlretq\n"
                 "1:\tmovl %2, %%eax\n\tmovl %%eax, %%ds\n\tmovl %%eax, %%es\n\tmovl %%eax, %%ss\n\t"
                 "ltr %w3"
                 :: "m"(segments), "i"(static_cast<int>(kCode)), "i"(static_cast<int>(kData)), "r"(kTask)
                 : "rax", "memory");
    // The floating-point registers are there, for the kernel and for programs: a loader need not have said so.
    constexpr arch_u64 kEmulated = 1 << 2, kWatched = 1 << 1, kSaved = 1 << 9 | 1 << 10;
    arch_u64 cr0, cr4;
    asm volatile("movq %%cr0, %0\n\tmovq %%cr4, %1" : "=r"(cr0), "=r"(cr4));
    asm volatile("movq %0, %%cr0\n\tmovq %1, %%cr4" :: "r"((cr0 & ~kEmulated) | kWatched), "r"(cr4 | kSaved));
    arch_gates_install();
}

arch_uptr arch_user_bytes(void) { return sizeof(Registers); }

void arch_user_init(void* memory, arch_uptr entry, arch_uptr stack_top, arch_uptr argument) {
    for (arch_uptr at = 0; at < sizeof(Registers); ++at) static_cast<unsigned char*>(memory)[at] = 0;
    auto& state  = *static_cast<Registers*>(memory);
    state.rip    = entry;
    state.rsp    = stack_top - 8;   // where a function finds the address it returns to, and its stack so aligned
    state.rdi    = argument;
    state.cs     = kUserCode;
    state.ss     = kUserData;
    state.rflags = 1 << 9 | 1 << 1;   // interrupts are taken; bit 1 is always set
    // The floating-point unit as the C convention has it at a program's start.
    *reinterpret_cast<unsigned short*>(state.floats) = 0x037F;
    *reinterpret_cast<arch_u32*>(state.floats + 24)  = 0x1F80;
}

void arch_user_run(void* memory, arch_trap_frame* why) {
    auto& state = *static_cast<Registers*>(memory);
    const arch_u64 tls = rdmsr(kFsBase);
    // What it may not have: other segments, ports, interrupts off.
    constexpr arch_u64 kOwnFlags = 0x240CD5;
    state.rflags = (state.rflags & kOwnFlags) | 1 << 9 | 1 << 1;
    wrmsr(kFsBase, state.tls);
    arch_user_enter(&state, &present().task.stacks[0]);
    wrmsr(kFsBase, tls);
    arch_trap_describe(why, state.vector, state.rip);
    state.rip = why->pc;
}

arch_uptr arch_user_get(const void* state, int which) {
    const arch_u64* const at = place(*static_cast<Registers*>(const_cast<void*>(state)), which);
    return at ? *at : 0;
}
void arch_user_set(void* state, int which, arch_uptr value) {
    if (arch_u64* const at = place(*static_cast<Registers*>(state), which)) *at = value;
}

int arch_user_arguments(void) { return 6; }
int arch_user_stack_arguments(void) { return 8; }   // behind the address it returns to

int arch_user_gate(void* to, arch_u32 number) {
    // mov $number, %eax; int $kCallVector; ret
    const unsigned char code[] = {0xB8, static_cast<unsigned char>(number), static_cast<unsigned char>(number >> 8),
                                  static_cast<unsigned char>(number >> 16), static_cast<unsigned char>(number >> 24),
                                  0xCD, kCallVector, 0xC3};
    for (unsigned at = 0; at < sizeof code; ++at) static_cast<volatile unsigned char*>(to)[at] = code[at];
    return sizeof code;
}

}  // extern "C"
