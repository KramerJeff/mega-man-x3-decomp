#ifndef MMX3_CHIP_H
#define MMX3_CHIP_H

#include <stdbool.h>
#include <stdint.h>

#define CHIP_RAM_BYTES 0xC00u
#define CHIP_ROM_BYTES 0x200000u
#define CHIP_MASK 0xFFFFFFu
#define CHIP_R(number) (1u << (number))

typedef struct {
    uint8_t *ram;
    const uint8_t *rom;
    uint32_t r[16];
} Chip;

static inline int32_t chip_signed(uint32_t value) {
    return (int32_t)((value & CHIP_MASK) ^ 0x800000u) - 0x800000;
}

static inline uint8_t chip_ram8(const Chip *c, uint32_t at) {
    at &= 0xFFFu;
    return at < CHIP_RAM_BYTES ? c->ram[at] : 0u;
}

static inline void set_chip_ram8(Chip *c, uint32_t at, uint8_t value) {
    at &= 0xFFFu;
    if (at < CHIP_RAM_BYTES) {
        c->ram[at] = value;
    }
}

static inline uint8_t chip_rom8(const Chip *c, uint32_t address) {
    uint32_t place = ((address >> 1) & 0x3F8000u) | (address & 0x7FFFu);
    if ((address & 0x8000u) == 0u) {
        return 0u;
    }
    return c->rom[place < CHIP_ROM_BYTES ? place : place - 0x80000u];
}

#define CHIP_JOB(name, outputs) void name(Chip *c)

#include "chip_jobs.h"

#endif
