/* The state of the game, in main memory. */
#include "rules/rules.h"

thing_t things[THINGS];
player_t players[PLAYERS];
bubble_t bubbles[BUBBLES];
shot_t shots[2];
thing_t bolts[2], skull;
item_t items[ITEMS];
uint8_t cells[CELLS + 128];
uint8_t attr[768 + 320];
game_t g;
uint8_t keys[PLAYERS];
tables_t tab;
event_t events[EVENTS];
uint8_t events_n;
