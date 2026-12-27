// A module's file, and putting it right for where it's put (docs/iop/modules.md): for the
// core's loader (module.c) and for the starter that loads a game's own first two modules
// (starter/starter.c), each of which includes this.

#pragma once

// --- The file's parts.

struct Elf {
    u8 magic[4], more[12];
    u16 type, machine;
    u32 version, entry, programs_at, sections_at, flags;
    u16 size, program_size, programs, section_size, sections, names;
};
struct Program {
    u32 type, at, address, physical, in_file, in_memory, flags, align;
};
struct Section {
    u32 name, type, flags, address, at, size, link, info, align, each;
};
struct About { // What the first program header is of
    u32 info, entry, gp, text_size, data_size, bss_size;
};
enum { MODULE = 0xFF80, ABOUT = 0x70000080, LOADS = 1, RELOCATIONS = 9 };

// The file's fields are on no boundary a compiler can count on once it's in lent memory at
// a file's offsets, but every offset in a module's file is of whole words, and so is what's
// lent.
static inline u32 word(const u8* at) {
    return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24;
}

// --- Putting it right for where it is. Every address in a module is as if it were at 0.

static int relocate(const u8* file, const struct Elf* elf, u8* base, u32* unknown) {
    for (u32 s = 0; s < elf->sections; ++s) {
        const struct Section* section =
            (const struct Section*)(file + elf->sections_at + s * elf->section_size);
        if (section->type != RELOCATIONS) {
            continue;
        }
        const u8* entries = file + section->at;
        const u32 count = section->size / 8;
        for (u32 i = 0; i < count; ++i) {
            u32* at = (u32*)(base + word(entries + i * 8));
            const u32 kind = word(entries + i * 8 + 4) & 0xFF;
            switch (kind) {
            case 0: // None: the entry is there and nothing is to be done (the ELF format's R_MIPS_NONE)
                break;
            case 2: // A whole address
                *at += (u32)base;
                break;
            case 4: // A jump's 26 bits
                *at = (*at & 0xFC000000) | ((((*at & 0x03FFFFFF) << 2) + (u32)base) >> 2 & 0x03FFFFFF);
                break;
            case 5: { // An address's high half: the low half is in the next of kind 6
                u32 low = 0;
                for (u32 next = i + 1; next < count; ++next) {
                    if ((word(entries + next * 8 + 4) & 0xFF) == 6) {
                        low = *(u32*)(base + word(entries + next * 8)) & 0xFFFF;
                        break;
                    }
                }
                const u32 address = (*at << 16) + (u32)(s32)(short)low + (u32)base;
                *at = (*at & 0xFFFF0000) | ((address + 0x8000) >> 16);
                break;
            }
            case 6: // And the low half
                *at = (*at & 0xFFFF0000) | ((*at + (u32)base) & 0xFFFF);
                break;
            default: // A kind not written
                *unknown = kind;
                return 0;
            }
        }
    }
    return 1;
}
