// The module that loader.c has loaded from the EE's memory: it says what it was started
// with, and stays if its first argument begins with an s.
#include <stdio.h>

int _start(int argc, char* argv[]) {
    int i;
    int length = 0;
    while (argc > 0 && argv[0][length]) {
        ++length;
    }
    // A line is ended first: Sony's prints the name it gives the module, with no end of line,
    // when there are arguments.
    printf("\nwatch:   the module is started: %d arguments, the first of %d letters that begins %02x %02x\n", argc, length,
           argc > 0 ? (unsigned char)argv[0][0] : 0, argc > 0 && length > 1 ? (unsigned char)argv[0][1] : 0);
    for (i = 1; i < argc; ++i) {
        printf("watch:   argument %d is '%s'\n", i, argv[i]);
    }
    return argc > 1 && argv[1][0] == 's' ? 0 : 1;
}
