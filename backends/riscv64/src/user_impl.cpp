// Programs without rights: their registers, and what the processor is told before the first runs.
#include <openarch/abi.h>

namespace {

struct Registers {
    arch_u64 pc;     // where x0 would be, which is always zero
    arch_u64 x[31];  // from x1 on
    arch_u64 f[32];
    arch_u64 fcsr, cause, value;
    arch_u64 unused[5];
};
static_assert(__builtin_offsetof(Registers, f) == 256 && __builtin_offsetof(Registers, fcsr) == 512 &&
                  __builtin_offsetof(Registers, value) == 528 && sizeof(Registers) % 64 == 0,
              "user.S has these places");

arch_u64* place(Registers& state, int which) noexcept {
    constexpr int kSp = 2, kTp = 4, kT0 = 5, kA0 = 10;
    switch (which) {
        case ARCH_USER_PC: return &state.pc;
        case ARCH_USER_STACK: return &state.x[kSp - 1];
        case ARCH_USER_TLS: return &state.x[kTp - 1];
        case ARCH_USER_NUMBER: return &state.x[kT0 - 1];
        case ARCH_USER_RESULT: return &state.x[kA0 - 1];
        default: break;
    }
    const int argument = which - ARCH_USER_ARGUMENT;
    return argument >= 0 && argument < 8 ? &state.x[kA0 - 1 + argument] : nullptr;
}

constexpr arch_u64 kFromProgram = 3ULL << 11;   // mstatus.MPP: zero is a program's rights
constexpr arch_u64 kInterrupts = 1ULL << 7;     // mstatus.MPIE: as it is returned to
constexpr arch_u64 kFloats = 3ULL << 13;        // mstatus.FS

}  // namespace

extern "C" {

void arch_user_enter(Registers* state);
void arch_trap_describe(arch_trap_frame* frame, arch_u64 cause, arch_u64 pc, arch_u64 value);

arch_uptr arch_user_processor_bytes(void) { return 16; }   // nothing, and no kernel asks for nothing

void arch_user_enable(void*) {
    asm volatile("csrs mstatus, %0" :: "r"(kFloats));
    // Physical memory is nobody's but machine mode's until an entry says otherwise. The page tables decide, where the
    // kernel has no entries of its own.
    arch_u64 entries;
    asm volatile("csrr %0, pmpcfg0" : "=r"(entries));
    if (!(entries & 0xFF)) {
        constexpr arch_u64 kAll = 0x1F;   // naturally aligned, read, write, execute
        asm volatile("csrw pmpaddr0, %0\n\tcsrs pmpcfg0, %1" :: "r"(~0ULL >> 10), "r"(kAll));
    }
}

arch_uptr arch_user_bytes(void) { return sizeof(Registers); }

void arch_user_init(void* memory, arch_uptr entry, arch_uptr stack_top, arch_uptr argument) {
    for (arch_uptr at = 0; at < sizeof(Registers) / 8; ++at) static_cast<arch_u64*>(memory)[at] = 0;
    auto& state = *static_cast<Registers*>(memory);
    state.pc    = entry;
    *place(state, ARCH_USER_STACK)    = stack_top;
    *place(state, ARCH_USER_ARGUMENT) = argument;
}

void arch_user_run(void* memory, arch_trap_frame* why) {
    auto& state = *static_cast<Registers*>(memory);
    asm volatile("csrc mstatus, %0\n\tcsrs mstatus, %1" :: "r"(kFromProgram), "r"(kInterrupts | kFloats));
    arch_user_enter(&state);
    arch_trap_describe(why, state.cause, state.pc, state.value);
    if (why->kind == ARCH_TRAP_CALL) why->pc = state.pc += 4;   // behind `ecall`
}

arch_uptr arch_user_get(const void* state, int which) {
    const arch_u64* const at = place(*static_cast<Registers*>(const_cast<void*>(state)), which);
    return at ? *at : 0;
}
void arch_user_set(void* state, int which, arch_uptr value) {
    if (arch_u64* const at = place(*static_cast<Registers*>(state), which)) *at = value;
}

int arch_user_arguments(void) { return 8; }
int arch_user_stack_arguments(void) { return 0; }

int arch_user_gate(void* to, arch_u32 number) {
    // lui t0, high; addiw t0, t0, low; ecall; ret
    constexpr arch_u32 kT0 = 5;
    const arch_u32 code[] = {((number + 0x800) & 0xFFFFF000) | kT0 << 7 | 0x37,
                             (number & 0xFFF) << 20 | kT0 << 15 | kT0 << 7 | 0x1B, 0x00000073, 0x00008067};
    for (int at = 0; at < 4; ++at) static_cast<volatile arch_u32*>(to)[at] = code[at];
    asm volatile("fence.i" ::: "memory");
    return sizeof code;
}

}  // extern "C"
