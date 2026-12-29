// Reads a file from host: and writes it back under another name: whether a program on
// Tabula's image reaches the emulator's own files. `try` builds it, runs it and compares.
#include <fcntl.h>
#include <kernel.h>
#include <stdio.h>
#include <unistd.h>
static char text[64];
int main(void) {
    int in = open("host:in.txt", O_RDONLY);
    int got = in >= 0 ? read(in, text + 3, 50) : -1;
    int out = open("host:out.txt", O_WRONLY | O_CREAT | O_TRUNC);
    int put = out >= 0 ? write(out, text + 3, got > 0 ? got : 0) : -1;
    printf("try: in %d got %d out %d put %d closes %d %d\n", in >= 0, got, out >= 0, put, close(in) >= 0, close(out) >= 0);
    for (;;) SleepThread();
    return 0;
}
