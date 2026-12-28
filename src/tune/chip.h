/* The three AY chips. Music on the first, effects on the other two. */
#ifndef CHIP_H
#define CHIP_H

#include <stdint.h>

#define CHIP_MUSIC   0xFF
#define CHIP_BEEPER  0xFE       /* A: the speaker's level; B: the item */
#define CHIP_JUMP    0xFD       /* A and B: a player in the air */

#ifdef HOST
void host_port(uint16_t port, uint8_t value);
extern uint8_t host_memory[65536];
#define chip_select(chip) host_port(0xFFFD, (chip))
#define ay(reg, value) (host_port(0xFFFD, (reg)), host_port(0xBFFD, (value)))
#define ORIGINAL(address) (host_memory + (address))
#else
#include <arch/zxn.h>
#define chip_select(chip) (IO_FFFD = (chip))
#define ay(reg, value) (IO_FFFD = (reg), IO_BFFD = (value))
#define ORIGINAL(address) ((const uint8_t *)(address))
#endif

/* The bits of the mixer that switch a tone or a noise off. */
#define MIX_ALL_OFF  0x3F
#define MIX_TONE_A   0x01
#define MIX_TONE_B   0x02
#define BY_ENVELOPE  16         /* a volume: the envelope sets it */

void music_init(void);
void music_frame(void);
void effects_init(void);
void effects_frame(void);
void effects_stop(void);

#endif
