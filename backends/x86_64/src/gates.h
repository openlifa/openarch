// What the traps and the programs of this backend share.
#ifndef OPENARCH_X86_64_GATES_H
#define OPENARCH_X86_64_GATES_H

#include <openarch/types.h>

// A program asks by this interrupt, the only one it may raise itself.
inline constexpr unsigned char kCallVector = 0x80;
// The stack of its own, of the task state's seven, on which a fault is taken that may find none.
inline constexpr unsigned kFaultStack = 1;

extern "C" {
// Loads the table of gates again, for the code segment there is now.
void arch_gates_install(void);
void arch_trap_describe(struct arch_trap_frame* frame, arch_u64 vector, arch_u64 pc);
}

#endif
