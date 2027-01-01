// mcpplibs.openarch.user: programs without rights. One runs by a call that comes back when it asks for something, does
// what it may not, or is interrupted; its registers are in the memory its kernel keeps for it.
module;
#include <openarch/abi.h>

export module mcpplibs.openarch.user;

export namespace arch {

enum class user_register {
    pc       = ARCH_USER_PC,
    stack    = ARCH_USER_STACK,
    tls      = ARCH_USER_TLS,
    number   = ARCH_USER_NUMBER,    // what it asks for
    result   = ARCH_USER_RESULT,    // what the function it asked by returns
    argument = ARCH_USER_ARGUMENT,  // the first of that function's
};

// For each processor, before the first program runs there: memory that stays, aligned to 16.
inline arch_uptr user_processor_bytes() noexcept { return ::arch_user_processor_bytes(); }
inline void enable_user(void* processor) noexcept { ::arch_user_enable(processor); }

// Of a program's registers, aligned to 64.
inline arch_uptr user_bytes() noexcept { return ::arch_user_bytes(); }
inline void init_user(void* state, arch_uptr entry, arch_uptr stack_top, arch_uptr argument) noexcept {
    ::arch_user_init(state, entry, stack_top, argument);
}

// With interrupts off, and they are off after; the program has them on.
inline void run_user(void* state, ::arch_trap_frame& why) noexcept { ::arch_user_run(state, &why); }

inline arch_uptr get(const void* state, user_register which) noexcept {
    return ::arch_user_get(state, static_cast<int>(which));
}
inline void set(void* state, user_register which, arch_uptr value) noexcept {
    ::arch_user_set(state, static_cast<int>(which), value);
}

// Of a C function's arguments so many are in registers; the others lie so many bytes above the stack register.
inline int user_arguments() noexcept { return ::arch_user_arguments(); }
inline int user_stack_arguments() noexcept { return ::arch_user_stack_arguments(); }
inline arch_uptr argument(const void* state, int which) noexcept {
    return ::arch_user_get(state, ARCH_USER_ARGUMENT + which);
}

// Writes a C function that asks for `number`; at most 32 bytes, and how many.
inline int write_gate(void* to, arch_u32 number) noexcept { return ::arch_user_gate(to, number); }

}  // namespace arch
