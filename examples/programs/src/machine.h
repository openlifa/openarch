// What the probe needs of each machine beside openarch.
#pragma once
#include "../../switch/src/machine.h"

#include <openarch/types.h>

using Ask = long (*)(long, long, long, long, long, long);

namespace machine {
// Where the image begins; `__stack_top` is its end.
extern const arch_u64 begin;
// Pages of devices that are used with a space: as many as there are, ended by zero.
extern const arch_u64 devices[];
// An interrupt in a moment; and it was taken.
void interrupt_soon();
void interrupt_taken();
// Leaves nothing in the floating-point registers of what they had.
void spoil_floats();
}  // namespace machine

// Of a program: has a value in a floating-point register alone while it asks, and returns what is there after.
extern "C" long program_keeps(Ask ask, long value);
