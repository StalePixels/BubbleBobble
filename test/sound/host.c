/* The sound code on this computer. It writes what the AYs get in each frame.
 *
 * usage: host MEMORY FAST number:frames ...      the tunes, a line for each frame
 *        host MEMORY effects                     the effects, a line for each frame
 * MEMORY is the original's 64K. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tune/tune.h"
#include "tune/chip.h"

uint8_t host_memory[65536];
static uint8_t chip = 0xFF, reg;
static int log_chip, started;

void host_port(uint16_t port, uint8_t value)
{
    if (port == 0xFFFD) {
        if (value >= 0xFD)
            chip = value;
        else
            reg = value;
    } else if (started && log_chip == CHIP_MUSIC && chip == CHIP_MUSIC) {
        printf(" %x=%02x", reg, value);
    } else if (started && log_chip != CHIP_MUSIC && chip != CHIP_MUSIC) {
        printf(" %d.%x=%02x", 0xFF - chip, reg, value);
    }
}

static void frames(const char *name, uint8_t n)
{
    while (n--) {
        printf("%s", name);
        started = 1;
        sound_frame();
        started = 0;
        printf("\n");
    }
}

#include "effects.h"

int main(int argc, char **argv)
{
    FILE *f = argc > 2 ? fopen(argv[1], "rb") : NULL;
    int i, n, tune;

    if (!f || fread(host_memory, 1, 65536, f) != 65536) {
        fprintf(stderr, "host: no memory file\n");
        return 2;
    }
    fclose(f);
    sound_init();
    if (!strcmp(argv[2], "effects")) {
        log_chip = 0;
        effects();
        return 0;
    }
    log_chip = CHIP_MUSIC;
    sound_fast = (uint8_t)atoi(argv[2]);
    for (i = 3; i < argc; ++i) {
        if (sscanf(argv[i], "%d:%d", &tune, &n) != 2)
            return 2;
        sound_tune = (uint8_t)tune;
        while (n--) {
            uint8_t before;

            sound_playing = 1;
            before = sound_playing;
            started = 1;
            putchar('.');
            sound_frame();
            started = 0;
            printf(" end=%d\n", before != sound_playing);
        }
    }
    return 0;
}
