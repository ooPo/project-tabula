// Restarts the IOP as a game does, naming an image of modules on the disc, and says what it
// finds after (docs/iop/restart.md). The image is nobody's: tools/mkrom makes it from
// module.c, which says what it finds when it's started. CASE picks what's asked:
//
//   1  an image with the module under two of the ROM's list's names: IGREETING, which the
//      ROM gives no version, and SECRMAN at the version the ROM's has, 1.3
//   2  an image with the module under a name the list doesn't have
//   3  an image that isn't on the disc
//   4  no image named at all, as many programs ask
//   5  an image with the module as SECRMAN at a version under the ROM's, 1.2
//   6  case 1's image, asked for from the IOP's side: a module on the disc, asker.c, is
//      loaded and asks with modload's ReBootStart
//
// It prints on the EE's serial port: the IOP's file service is one of the things restarted.

#define NEWLIB_PORT_AWARE
#include <fileio.h>
#include <iopcontrol.h>
#include <kernel.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <stdio.h>

static char line[160];
static char buffer[64] __attribute__((aligned(64)));

static void say(void) {
    for (const char* at = line; *at; ++at) {
        *(volatile unsigned char*)0x1000F180 = (unsigned char)*at;
    }
}

static const char* const asked[] __attribute__((unused)) = {
    0, "rom0:UDNL cdrom0:\\LISTED.IMG;1", "rom0:UDNL cdrom0:\\UNLISTED.IMG;1",
    "rom0:UDNL cdrom0:\\NONE.IMG;1", "", "rom0:UDNL cdrom0:\\OLDER.IMG;1",
};

int main(void) {
    SifInitRpc(0);
    sprintf(line, "watch: case %d asks\n", CASE);
    say();
#if CASE == 6
    SifLoadFileInit();
    sprintf(line, "watch: the asking module loaded %d\n", SifLoadModule("cdrom0:\\ASKER.IRX;1", 0, 0) > 0);
    say();
    // What SifIopReset does on this side but for the asking: the libraries forget the IOP
    // that's going, and the flag that's waited for is put down
    SifLoadFileExit();
    SifExitRpc();
    SifStopDma();
    SifSetReg(SIF_REG_SMFLAG, SIF_STAT_BOOTEND);
    SifSetReg(SIF_REG_SMFLAG, SIF_STAT_SIFINIT);
    SifSetReg(SIF_REG_SMFLAG, SIF_STAT_CMDINIT);
    SifSetReg(SIF_SYSREG_RPCINIT, 0);
    SifSetReg(SIF_SYSREG_SUBADDR, 0);
#else
    int sent = SifIopReset(asked[CASE], 0);
    sprintf(line, "watch: reset-returned %d\n", sent);
    say();
#endif
    while (!SifIopSync()) {
    }
    sprintf(line, "watch: the IOP is back\n");
    say();
    SifInitRpc(0);
    SifLoadFileInit();
    fioInit();
    int fd = fioOpen("cdrom0:\\HELLO.TXT;1", FIO_O_RDONLY);
    int got = fd < 0 ? fd : fioRead(fd, buffer, 63);
    sprintf(line, "watch: read-the-disc-after %d\n", got);
    say();
    sprintf(line, "watch: load-a-rom-module-after %d\n", SifLoadModule("rom0:SIO2MAN", 0, 0) > 0);
    say();
    sprintf(line, "watch: all finished\n");
    say();
    SleepThread();
    return 0;
}
