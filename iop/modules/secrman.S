# SECRMAN as a module of its own (secrman.c), for the emulator only.

#include "piece.inc"

    PIECE   Tabula_card_answers, 0x0104

    IMPORTS loadcore, 0x0101
    IMPORT  register_library, 6
    IMPORTS_END
