#ifndef MMX3_CX4_COMMON_H
#define MMX3_CX4_COMMON_H

#include "chip.h"

enum {
    TABLE_INVERSE = 0x000,
    TABLE_ROOT = 0x100,
    TABLE_SINE = 0x200,
    TABLE_ARCSINE = 0x280,
    TABLE_TANGENT = 0x300,
    TABLE_COSINE = 0x380,
    TABLE_WORDS = 0x400,
};

typedef struct {
    int32_t sine;
    int32_t cosine;
} Turn;

typedef struct {
    int32_t x;
    int32_t y;
    int32_t z;
} Point;

static inline int32_t fit(int64_t value) {
    return chip_signed((uint32_t)((uint64_t)value & CHIP_MASK));
}

static inline uint32_t word24(int64_t value) {
    return (uint32_t)((uint64_t)value & CHIP_MASK);
}

static inline int32_t scaled(int32_t value, int32_t scale, uint32_t fraction_bits) {
    return fit(((int64_t)value * scale) >> fraction_bits);
}

uint32_t table_at(uint32_t index);

uint8_t ram8(const Chip *c, uint32_t at);
uint16_t ram16(const Chip *c, uint32_t at);
uint32_t ram24(const Chip *c, uint32_t at);
void set_ram8(Chip *c, uint32_t at, uint32_t value);
void set_ram16(Chip *c, uint32_t at, uint32_t value);
void set_ram24(Chip *c, uint32_t at, uint32_t value);
uint8_t bus8(const Chip *c, uint32_t address);

Turn turn_from_step(uint32_t step, uint32_t dropped_bits);
Turn turn_from_byte(uint32_t angle);
void turn_point(Point *point, const Turn turns[3]);

int32_t tangent(uint32_t angle);

uint32_t gap(uint32_t a, uint32_t b);
int32_t minor_step(uint32_t minor, uint32_t major, uint32_t dropped_bits);

#endif
