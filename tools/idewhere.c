/* idewhere [UNIT] - which IDE port are scsi.device's drives on? Reads blocks through scsi.device and shows the address registers
 * of the motherboard's port ($DA2000) and of a TF1230/TF1232's ($DA4000) after each: the one that follows the block numbers is it.
 * Reads only. For an A1200. */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <exec/libraries.h>
#include <proto/exec.h>
#include <stdio.h>
#include <stdlib.h>

#define REG8(base, n) (*(volatile UBYTE *)((base) + (n) * 4 + 2))

int main(int argc, char **argv)
{
    static const UWORD lba[4] = { 0x155, 0x2aa, 0x133, 0x2cc };
    struct MsgPort *p = CreateMsgPort();
    struct IOStdReq *io = p ? (struct IOStdReq *)CreateIORequest(p, sizeof(*io)) : NULL;
    UBYTE *buf = AllocMem(512, MEMF_PUBLIC);
    int i, n, unit = argc > 1 ? atoi(argv[1]) : 0;
    if (!io || !buf) return 20;
    if (OpenDevice("scsi.device", unit, (struct IORequest *)io, 0)) { printf("scsi.device unit %d: error %d\n", unit, io->io_Error); return 10; }
    printf("%s", (char *)io->io_Device->dd_Library.lib_IdString);
    printf("block  error  TF count low mid high head status   Gayle count low mid high head status\n");
    for (i = 0; i < 4; i++) {
        UBYTE r[2][8];
        io->io_Command = CMD_READ; io->io_Data = buf; io->io_Length = 512; io->io_Offset = (ULONG)lba[i] << 9;
        DoIO((struct IORequest *)io);
        for (n = 2; n < 7; n++) r[0][n] = REG8(0xDA4000UL, n);
        r[0][7] = REG8(0xDA501AUL - 2, 0);
        for (n = 2; n < 7; n++) r[1][n] = REG8(0xDA2000UL, n);
        r[1][7] = REG8(0xDA301AUL - 2, 0);
        printf("$%03x   %5d ", lba[i], io->io_Error);
        for (n = 2; n < 8; n++) printf("  %02x", r[0][n]);
        printf("       ");
        for (n = 2; n < 8; n++) printf("  %02x", r[1][n]);
        printf("\n");
    }
    CloseDevice((struct IORequest *)io);
    FreeMem(buf, 512);
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(p);
    return 0;
}
