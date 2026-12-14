// For scripts/image-test: says how big the code of each of the first modules in the IOP's
// list is, from LOADCORE's own list of them, which tells whether a restart took the
// image's module in place of the ROM's: Tabula's is another size.

#include <loadcore.h>

int over_printf(const char* format, ...);

int _start(int argc, char* argv[]) {
    int place = 0;
    over_printf("image: the first modules' code, in bytes:");
    for (ModuleInfo_t* module = GetLoadcoreInternalData()->image_info; module && place < 6;
         module = module->next, ++place) {
        over_printf(" %d", module->text_size);
    }
    over_printf("\n");
    return 1; // And leaves
}
