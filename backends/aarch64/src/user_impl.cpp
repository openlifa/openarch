// Programs without rights: their registers, and what the processor is told before the first runs.
#include <openarch/abi.h>

namespace {

struct alignas(16) Float {
    arch_u64 half[2];
};
struct Registers {
    arch_u64 x[31];
    arch_u64 sp, pc, pstate, slot, esr, far, fpsr, fpcr;
    arch_u64 tls;
    Float v[32];
};
static_assert(__builtin_offsetof(Registers, sp) == 31 * 8 && __builtin_offsetof(Registers, fpcr) == 38 * 8 &&
                  __builtin_offsetof(Registers, v) == 40 * 8,
              "user.S has these places");

arch_u64* place(Registers& state, int which) noexcept {
    switch (which) {
        case ARCH_USER_PC: return &state.pc;
        case ARCH_USER_STACK: return &state.sp;
        case ARCH_USER_TLS: return &state.tls;
        case ARCH_USER_NUMBER: return &state.x[8];
        case ARCH_USER_RESULT: return &state.x[0];
        default: break;
    }
    const int argument = which - ARCH_USER_ARGUMENT;
    return argument >= 0 && argument < 8 ? &state.x[argument] : nullptr;
}

}  // namespace

extern "C" {

void arch_user_enter(Registers* state);
void arch_trap_describe(arch_trap_frame* frame, arch_u64 slot, arch_u64 esr, arch_u64 pc, arch_u64 far);

arch_uptr arch_user_processor_bytes(void) { return 16; }   // nothing, and no kernel asks for nothing

void arch_user_enable(void*) {
    constexpr arch_u64 kFloats = 3ULL << 20;   // the floating-point registers are the kernel's and the program's
    arch_u64 access;
    asm volatile("mrs %0, cpacr_el1" : "=r"(access));
    asm volatile("msr cpacr_el1, %0\n\tisb" :: "r"(access | kFloats));
}

arch_uptr arch_user_bytes(void) { return sizeof(Registers); }

void arch_user_init(void* memory, arch_uptr entry, arch_uptr stack_top, arch_uptr argument) {
    for (arch_uptr at = 0; at < sizeof(Registers) / 8; ++at) static_cast<arch_u64*>(memory)[at] = 0;
    auto& state = *static_cast<Registers*>(memory);
    state.pc    = entry;
    state.sp    = stack_top;
    state.x[0]  = argument;
}

void arch_user_run(void* memory, arch_trap_frame* why) {
    auto& state = *static_cast<Registers*>(memory);
    constexpr arch_u64 kConditions = 0xFULL << 28;   // all else is rights, and zero is none of them
    state.pstate &= kConditions;
    arch_u64 tls, masks;
    asm volatile("mrs %0, tpidr_el0\n\tmrs %1, daif" : "=r"(tls), "=r"(masks));
    asm volatile("msr tpidr_el0, %0" :: "r"(state.tls));
    arch_user_enter(&state);
    asm volatile("mrs %0, tpidr_el0" : "=r"(state.tls));
    asm volatile("msr tpidr_el0, %0\n\tmsr daif, %1" :: "r"(tls), "r"(masks | 1 << 7));
    arch_trap_describe(why, state.slot, state.esr, state.pc, state.far);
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
    // mov w8, #low; movk w8, #high, lsl #16; svc #0; ret
    const arch_u32 code[] = {0x52800008 | (number & 0xFFFF) << 5, 0x72A00008 | (number >> 16) << 5, 0xD4000001, 0xD65F03C0};
    for (int at = 0; at < 4; ++at) static_cast<volatile arch_u32*>(to)[at] = code[at];
    // Instructions are fetched from another cache than these were written to.
    const auto first = reinterpret_cast<arch_u64>(to) & ~15ULL;
    for (arch_u64 line = first; line < reinterpret_cast<arch_u64>(to) + sizeof code; line += 16)
        asm volatile("dc cvau, %0\n\tdsb ish\n\tic ivau, %0" :: "r"(line) : "memory");
    asm volatile("dsb ish\n\tisb" ::: "memory");
    return sizeof code;
}

}  // extern "C"
