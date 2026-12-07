// The EE's kernel. So far it says that it's there.

typedef unsigned char u8;

#define SERIAL (*(volatile u8*)0xB000F180) // The EE's serial port, which takes a letter

static void say(const char* text) {
    while (*text) {
        SERIAL = (u8)*text++;
    }
}

void kernel_main(void) {
    say("tabula: the EE's kernel is up\n");
    for (;;) {
    }
}
