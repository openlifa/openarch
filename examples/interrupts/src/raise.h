// What a machine has to raise a line by, without a device that would do so by itself.
#ifndef OPENARCH_PROBE_RAISE_H
#define OPENARCH_PROBE_RAISE_H

namespace machine {
extern const unsigned kRaised;  // the line, of level 1
void raise();
void lower();
// What only some machines have; true where there is nothing to check.
bool cycles_hold();
}

#endif
