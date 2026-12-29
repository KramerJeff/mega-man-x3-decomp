#ifndef MMX3_GAME_H
#define MMX3_GAME_H

#include "machine.h"

static inline uint8_t high_byte(uint32_t value) {
    return (uint8_t)(value >> 8);
}

static inline void set_a8(Game *g, uint8_t value) {
    g->a = (uint16_t)((g->a & 0xFF00u) | value);
}

static inline uint8_t ram8(const Game *g, uint32_t at) {
    return g->ram[at & 0x1FFFFu];
}

static inline uint16_t ram16(const Game *g, uint32_t at) {
    return (uint16_t)(ram8(g, at) | (ram8(g, at + 1u) << 8));
}

static inline void set_ram8(Game *g, uint32_t at, uint8_t value) {
    g->ram[at & 0x1FFFFu] = value;
}

static inline void set_ram16(Game *g, uint32_t at, uint16_t value) {
    set_ram8(g, at, (uint8_t)value);
    set_ram8(g, at + 1u, (uint8_t)(value >> 8));
}

static inline uint32_t ram24(const Game *g, uint32_t at) {
    return (uint32_t)ram16(g, at) | ((uint32_t)ram8(g, at + 2u) << 16);
}

static inline uint8_t obj8(const Game *g, uint32_t field) {
    return ram8(g, (uint16_t)(g->dp + field));
}

static inline uint16_t obj16(const Game *g, uint32_t field) {
    return ram16(g, (uint16_t)(g->dp + field));
}

static inline uint32_t obj24(const Game *g, uint32_t field) {
    return ram24(g, (uint16_t)(g->dp + field));
}

static inline void set_obj8(Game *g, uint32_t field, uint8_t value) {
    set_ram8(g, (uint16_t)(g->dp + field), value);
}

static inline void set_obj16(Game *g, uint32_t field, uint16_t value) {
    set_ram16(g, (uint16_t)(g->dp + field), value);
}

static inline uint8_t rom8(const Game *g, uint32_t address) {
    return g->rom[((address >> 1) & 0x1F8000u) | (address & 0x7FFFu)];
}

static inline uint16_t rom16(const Game *g, uint32_t address) {
    return (uint16_t)(rom8(g, address) | (rom8(g, address + 1u) << 8));
}

static inline uint32_t rom24(const Game *g, uint32_t address) {
    return (uint32_t)rom16(g, address) | ((uint32_t)rom8(g, address + 2u) << 16);
}

static inline uint8_t reg_read8(Game *g, uint32_t address) {
    return g->machine->read(g, address);
}

static inline uint16_t reg_read16(Game *g, uint32_t address) {
    uint8_t low = reg_read8(g, address);
    return (uint16_t)(low | (reg_read8(g, address + 1u) << 8));
}

static inline void reg_write8(Game *g, uint32_t address, uint8_t value) {
    g->machine->write(g, address, value);
}

static inline void reg_write16(Game *g, uint32_t address, uint16_t value) {
    reg_write8(g, address, (uint8_t)value);
    reg_write8(g, address + 1u, (uint8_t)(value >> 8));
}

static inline uint8_t mem8(Game *g, uint32_t address) {
    uint32_t bank = (address >> 16) & 0xFFu;
    uint32_t low = address & 0xFFFFu;
    if ((bank & 0xFEu) == 0x7Eu) {
        return ram8(g, address);
    }
    if ((bank & 0x40u) == 0u && low < 0x2000u) {
        return ram8(g, low);
    }
    return low >= 0x8000u ? rom8(g, address & 0x7FFFFFu) : reg_read8(g, address);
}

static inline uint16_t mem16(Game *g, uint32_t address) {
    uint8_t low = mem8(g, address);
    return (uint16_t)(low | (mem8(g, address + 1u) << 8));
}

static inline uint32_t mem24(Game *g, uint32_t address) {
    return (uint32_t)mem16(g, address) | ((uint32_t)mem8(g, address + 2u) << 16);
}

static inline void set_mem8(Game *g, uint32_t address, uint8_t value) {
    uint32_t bank = (address >> 16) & 0xFFu;
    uint32_t low = address & 0xFFFFu;
    if ((bank & 0xFEu) == 0x7Eu) {
        set_ram8(g, address, value);
    } else if ((bank & 0x40u) == 0u && low < 0x2000u) {
        set_ram8(g, low, value);
    } else if (low < 0x8000u) {
        reg_write8(g, address, value);
    }
}

static inline void set_mem16(Game *g, uint32_t address, uint16_t value) {
    set_mem8(g, address, (uint8_t)value);
    set_mem8(g, address + 1u, (uint8_t)(value >> 8));
}

static inline uint8_t near8(Game *g, uint32_t at) {
    return mem8(g, ((uint32_t)g->db << 16) + at);
}

static inline uint16_t near16(Game *g, uint32_t at) {
    return mem16(g, ((uint32_t)g->db << 16) + at);
}

static inline void set_near8(Game *g, uint32_t at, uint8_t value) {
    set_mem8(g, ((uint32_t)g->db << 16) + at, value);
}

static inline void set_near16(Game *g, uint32_t at, uint16_t value) {
    set_mem16(g, ((uint32_t)g->db << 16) + at, value);
}

static inline void copy_bytes(Game *g, uint32_t to, uint32_t from, uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        set_mem8(g, to + i, mem8(g, from + i));
    }
}

static inline void wait_a_little(Game *g) {
    g->machine->pass_time(g);
}

#define ROUTINE(name) void name(Game *g)
#define ROUTINE_RETURNS(name, outputs) void name(Game *g)

#include "names.h"
#include "routines.h"

#endif
