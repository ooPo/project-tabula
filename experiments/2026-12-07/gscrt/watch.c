// The fallback's instrument: calls SetGsCrt with the arguments it's built with and sleeps, so
// that the emulator's --dump-ram shows what the kernel under it left in the GS's registers.
#include <kernel.h>
int main(void) {
    SetGsCrt(INTERLACE, MODE, FFMD);
    for (;;) {
        SleepThread();
    }
    return 0;
}
