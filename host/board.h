#ifndef MMX3_BOARD_H
#define MMX3_BOARD_H

#include "cart.h"
#include "cx4.h"
#include "snes.h"

typedef struct {
    Cart cart;
    Cx4 chip;
    uint64_t clocks_given;
    uint8_t *cx4_seen;
} Board;

#endif
