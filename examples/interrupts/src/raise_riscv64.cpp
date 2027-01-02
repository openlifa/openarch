// QEMU's `virt': the software interrupt of processor 0 (CLINT).
#include "raise.h"

namespace machine {
const unsigned kRaised = 3;
void raise() { *reinterpret_cast<volatile unsigned*>(0x02000000) = 1; }
void lower() { *reinterpret_cast<volatile unsigned*>(0x02000000) = 0; }
bool cycles_hold() { return true; }
}
