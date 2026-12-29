#include "common.h"

#include <math.h>

#define HALF_PI 1.57079632679489661923
#define ROUNDING_GUARD 1e-6
#define FOLDED_RAM 0x400u
#define MIRRORED_ROM 0x80000u
#define QUARTER 0x80u

static uint32_t whole(double value) {
    double floored = floor(value + ROUNDING_GUARD);
    return floored > CHIP_MASK ? CHIP_MASK : (uint32_t)floored;
}

uint32_t table_at(uint32_t index) {
    index %= TABLE_WORDS;
    double part = (index % QUARTER) / 128.0;
    double angle = part * HALF_PI;
    if (index == TABLE_INVERSE) {
        return CHIP_MASK;
    }
    if (index < TABLE_ROOT) {
        return 0x800000u / index;
    }
    if (index < TABLE_SINE) {
        return whole(0x100000 * sqrt(index - TABLE_ROOT));
    }
    if (index < TABLE_ARCSINE) {
        return whole(0x1000000 * sin(angle));
    }
    if (index < TABLE_TANGENT) {
        return whole(0x800000 / HALF_PI * asin(part));
    }
    if (index < TABLE_COSINE) {
        return whole(0x10000 * tan(angle));
    }
    return whole(0x1000000 * cos(angle));
}

static uint32_t ram_place(uint32_t at) {
    at &= 0xFFFu;
    return at < CHIP_RAM_BYTES ? at : at - FOLDED_RAM;
}

uint8_t ram8(const Chip *c, uint32_t at) {
    return c->ram[ram_place(at)];
}

uint16_t ram16(const Chip *c, uint32_t at) {
    return (uint16_t)(ram8(c, at) | (ram8(c, at + 1u) << 8));
}

uint32_t ram24(const Chip *c, uint32_t at) {
    return ram16(c, at) | ((uint32_t)ram8(c, at + 2u) << 16);
}

void set_ram8(Chip *c, uint32_t at, uint32_t value) {
    c->ram[ram_place(at)] = (uint8_t)value;
}

void set_ram16(Chip *c, uint32_t at, uint32_t value) {
    set_ram8(c, at, value);
    set_ram8(c, at + 1u, value >> 8);
}

void set_ram24(Chip *c, uint32_t at, uint32_t value) {
    set_ram16(c, at, value);
    set_ram8(c, at + 2u, value >> 16);
}

uint8_t bus8(const Chip *c, uint32_t address) {
    uint32_t place = ((address >> 1) & 0x3F8000u) | (address & 0x7FFFu);
    if ((address & 0x40E000u) == 0x6000u) {
        return chip_ram8(c, address);
    }
    if ((address & 0x8000u) == 0u || place >= CHIP_ROM_BYTES + MIRRORED_ROM) {
        return 0u;
    }
    return c->rom[place < CHIP_ROM_BYTES ? place : place - MIRRORED_ROM];
}

Turn turn_from_step(uint32_t step, uint32_t dropped_bits) {
    uint32_t quarters = step / QUARTER;
    uint32_t part = step % QUARTER;
    Turn turn;
    if (quarters & 1u) {
        part = QUARTER - part;
    }
    if (part == QUARTER) {
        turn.sine = (int32_t)(CHIP_MASK >> dropped_bits);
        turn.cosine = 0;
    } else {
        turn.sine = (int32_t)(table_at(TABLE_SINE + part) >> dropped_bits);
        turn.cosine = (int32_t)(table_at(TABLE_COSINE + part) >> dropped_bits);
    }
    if (quarters & 2u) {
        turn.sine = -turn.sine;
    }
    if ((quarters + 1u) & 2u) {
        turn.cosine = -turn.cosine;
    }
    return turn;
}

Turn turn_from_byte(uint32_t angle) {
    return turn_from_step((angle & 0xFFu) << 2, 8u);
}

static void turn_pair(int32_t *a, int32_t *b, Turn turn) {
    int32_t new_a = fit((int64_t)scaled(*a, turn.cosine, 16u) + scaled(*b, turn.sine, 16u));
    int32_t new_b = fit((int64_t)scaled(*b, turn.cosine, 16u) - scaled(*a, turn.sine, 16u));
    *a = new_a;
    *b = new_b;
}

void turn_point(Point *point, const Turn turns[3]) {
    turn_pair(&point->y, &point->z, turns[0]);
    turn_pair(&point->z, &point->x, turns[1]);
    turn_pair(&point->x, &point->y, turns[2]);
}

int32_t tangent(uint32_t angle) {
    angle &= 0xFFu;
    if (angle < QUARTER) {
        return fit(table_at(TABLE_TANGENT + angle));
    }
    return fit(-(int64_t)table_at(TABLE_TANGENT + 0xFFu - angle));
}

uint32_t gap(uint32_t a, uint32_t b) {
    return a < b ? b - a : a - b;
}

int32_t minor_step(uint32_t minor, uint32_t major, uint32_t dropped_bits) {
    return minor == 0u ? 0 : fit((int64_t)(table_at(TABLE_INVERSE + major) >> dropped_bits) * minor);
}
