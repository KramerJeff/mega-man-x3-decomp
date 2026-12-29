#ifndef MMX3_MACHINE_H
#define MMX3_MACHINE_H

#include <stdbool.h>
#include <stdint.h>

#define OUT_A 0x01u
#define OUT_X 0x02u
#define OUT_Y 0x04u
#define OUT_CARRY 0x08u
#define OUT_ZERO 0x10u
#define OUT_NEGATIVE 0x20u
#define OUT_A8 0x40u
#define OUT_OVERFLOW 0x80u
#define OUT_A_HIGH 0x100u

typedef struct Game Game;

typedef struct {
    uint8_t (*read)(Game *g, uint32_t address);
    void (*write)(Game *g, uint32_t address, uint8_t value);
    void (*call)(Game *g, uint32_t routine);
    void (*pass_time)(Game *g);
} Machine;

struct Game {
    uint8_t *ram;
    const uint8_t *rom;
    const Machine *machine;
    void *host;
    uint16_t a;
    uint16_t x;
    uint16_t y;
    uint16_t dp;
    uint8_t db;
    bool c;
    bool z;
    bool n;
    bool v;
};

#endif
