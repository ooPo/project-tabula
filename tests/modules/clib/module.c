// What ten more of the IOP's C library's functions do, seen in the emulator under Sony's
// BIOS: watched, not measured (docs/design.md). They're the ones the network's modules
// ask for that no game of the census had (docs/history/monitor.md). The calls are made through
// pointers so that the compiler can't answer any of them itself.

#include <ctype.h>
#include <setjmp.h>
#include <stdio.h>
#include <sysclib.h>

#undef bzero
extern void bzero(void*, size_t);

static void* (*volatile moves)(void*, const void*, size_t) = memmove;
static void (*volatile zeroes)(void*, size_t) = bzero;
static char* (*volatile last_of)(const char*, int) = strrchr;
static char* (*volatile token)(char*, const char*) = strtok;
static long (*volatile number)(const char*, char**, int) = strtol;
static unsigned long (*volatile unsigned_number)(const char*, char**, int) = strtoul;
static char (*volatile lower)(char) = _tolower;
static unsigned char (*volatile class_of)(char) = look_ctype_table;

static jmp_buf place;
static volatile int stage;

static void jumps(int value) {
    longjmp(place, value);
}

static void numbers(const char* text, int base) {
    char* end = 0;
    const long value = number(text, &end, base);
    char* unsigned_end = 0;
    const unsigned long other = unsigned_number(text, &unsigned_end, base);
    printf("watch: '%s' in base %d: strtol %d and stops after %d, strtoul %u and stops after %d\n", text,
           base, (int)value, (int)(end - text), (unsigned)other, (int)(unsigned_end - text));
}

int _start(int argc, char* argv[]) {
    static char text[32];
    int i;

    // memmove, where the two overlap either way, and what it returns
    for (i = 0; i < 10; ++i) {
        text[i] = (char)('0' + i);
    }
    text[10] = 0;
    printf("watch: memmove-returns-its-first %d\n", moves(text + 2, text, 6) == text + 2);
    printf("watch: memmove-upwards '%s'\n", text);
    moves(text, text + 3, 6);
    printf("watch: memmove-downwards '%s'\n", text);
    moves(text, text, 0);
    printf("watch: memmove-of-nothing '%s'\n", text);

    // bzero
    for (i = 0; i < 8; ++i) {
        text[i] = 'x';
    }
    text[8] = 0;
    zeroes(text + 2, 3);
    printf("watch: bzero-of-three %d %d %d %d %d %d\n", text[1], text[2], text[3], text[4], text[5], text[8]);

    // strrchr
    static const char words[] = "one,two,three";
    printf("watch: strrchr-the-last-comma %d\n", (int)(last_of(words, ',') - words));
    printf("watch: strrchr-of-none-is-nothing %d\n", last_of(words, 'z') == 0);
    printf("watch: strrchr-of-the-end %d\n", (int)(last_of(words, 0) - words));
    printf("watch: strrchr-in-an-empty-text-is-nothing %d\n", last_of("", 'a') == 0);

    // strtok, which keeps its place between calls
    static char list[] = ",,one, two;;three,";
    char* part = token(list, ",;");
    printf("watch: strtok-first '%s' at %d\n", part, (int)(part - list));
    part = token(0, ",;");
    printf("watch: strtok-second '%s' at %d\n", part, (int)(part - list));
    part = token(0, ";");
    printf("watch: strtok-third-with-other-ends '%s' at %d\n", part, (int)(part - list));
    part = token(0, ",;");
    printf("watch: strtok-fourth '%s' at %d\n", part ? part : "(nothing)", part ? (int)(part - list) : -1);
    part = token(0, ",;");
    printf("watch: strtok-after-the-end-is-nothing %d\n", part == 0);
    part = token(0, ",;");
    printf("watch: strtok-again-is-nothing %d\n", part == 0);
    static char only_ends[] = ",,,";
    printf("watch: strtok-of-only-ends-is-nothing %d\n", token(only_ends, ",") == 0);
    static char whole[] = "whole";
    part = token(whole, ",");
    printf("watch: strtok-with-no-end '%s'\n", part);

    // strtol and strtoul
    numbers("123", 10);
    numbers("  -45x", 10);
    numbers("+7", 10);
    numbers("0x1F", 16);
    numbers("1f", 16);
    numbers("0x1F", 0);
    numbers("017", 0);
    numbers("017", 8);
    numbers("19", 8);
    numbers("12", 0);
    numbers("z", 36);
    numbers("", 10);
    numbers("abc", 10);
    numbers("-", 10);
    numbers("0x", 16);
    numbers("2147483647", 10);
    numbers("2147483648", 10);
    numbers("-2147483648", 10);
    numbers("-2147483649", 10);
    numbers("4294967295", 10);
    numbers("4294967296", 10);
    numbers("99999999999", 10);
    numbers("  x", 10);
    numbers("0x", 0);
    numbers("0X1f", 16);
    numbers("0X1f", 0);
    numbers("-0x10", 16);
    numbers("- 5", 10);
    numbers("1F", 10);
    for (i = 8; i < 15; ++i) { // What counts as space before a number
        text[0] = (char)i;
        text[1] = '8';
        text[2] = 0;
        char* end = 0;
        const long value = number(text, &end, 10);
        printf("watch: character %d before a number: strtol %d and stops after %d\n", i, (int)value, (int)(end - text));
    }
    numbers("101", 2);
    printf("watch: strtol-with-no-end-asked-for %d\n", (int)number("31 ", 0, 10));

    // _tolower and the table of what each character is
    printf("watch: tolower");
    for (i = 0; i < 128; i += 5) {
        printf(" %d", lower((char)i));
    }
    printf("\n");
    for (i = 0; i < 128; i += 16) {
        int j;
        printf("watch: character-table %3d:", i);
        for (j = 0; j < 16; ++j) {
            printf(" %02x", class_of((char)(i + j)));
        }
        printf("\n");
    }

    // setjmp and longjmp
    register int kept __asm__("s3") = 0x5150;
    i = setjmp(place);
    printf("watch: setjmp-returns %d at stage %d, a kept register is as it was %d\n", i, stage, kept == 0x5150);
    if (stage == 0) {
        stage = 1;
        kept = 7;
        jumps(42);
    } else if (stage == 1) {
        stage = 2;
        jumps(0);
    } else if (stage == 2) {
        stage = 3;
        jumps(-3);
    }
    printf("watch: module finished\n");
    return 1;
}
