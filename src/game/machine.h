/* Main memory: the interrupt, the keys, and what the banks share. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* --- time --- */
extern volatile uint8_t frames;         /* counts the frames of the display */
extern uint8_t slow;                    /* 1: 60 frames a second */
void machine_start(void);
void frame_wait(void);                  /* for the start of the next frame */

/* --- sprites --- */
#define SPRITES 56
extern uint8_t sprites[SPRITES * 5];    /* the five attributes of each */
extern volatile uint8_t sprites_ready;  /* 1: the interrupt sends them and sets it to 0 */

/* --- keys --- */
typedef struct { uint8_t port, mask; } key_t;   /* the high byte, or 0x1F for the joystick */
extern key_t controls[2][4];            /* left, right, jump, bubble */
void keys_read(void);                   /* sets keys[] of the rules */
uint8_t key_down(uint8_t port, uint8_t mask);
uint8_t key_code(void);                 /* the ASCII code of a key that is down, 1 CAPS, 2 SYMBOL, or 0 */
uint8_t key_hit(void);                  /* the same, once for each press */

#define PORT_1_5    0xF7
#define PORT_CAPS   0xFE
#define PORT_SPACE  0x7F

/* --- memory --- */
void page0(uint8_t page);               /* MMU0 */
void page1(uint8_t page);               /* MMU1 */
uint8_t orig_byte(uint16_t address);    /* any byte of the original, through MMU1 */

#endif
