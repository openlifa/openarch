// The Xtensa half of the probe's machine: an ESP32-S3, in the emulator or on the board.
import mcpplibs.esp_rt;

#include "machine.h"

extern "C" int probe_main();

namespace machine {

void putc(char c) { board::put(c); }
void print(const char* s) { board::say(s); }
void print_int(int v) {
    if (v < 0) putc('-');
    board::say(v < 0 ? 0u - static_cast<unsigned>(v) : static_cast<unsigned>(v));
}
[[noreturn]] void poweroff(int code) { board::end(code); }

}  // namespace machine

int main() { machine::poweroff(probe_main()); }
