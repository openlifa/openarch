// The processor's own line for software. It is lowered as its interrupt is taken, before the handler.
#include "raise.h"

namespace machine {
const unsigned kRaised = 7;
void raise() { asm volatile("wsr.intset %0\n\trsync" : : "a"(1u << kRaised)); }
void lower() { asm volatile("wsr.intclear %0\n\trsync" : : "a"(1u << kRaised)); }
}
