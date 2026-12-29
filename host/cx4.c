#include "cx4.h"

#include <math.h>
#include <string.h>

#define WORD 0xFFFFFFu
#define SIGN 0x800000u
#define NO_TAG 0xFFFFFFFFu
#define PAGE_BYTES (CX4_PAGE_WORDS * 2u)
#define HALF_PI 1.57079632679489661923
#define EXACT 1e-6

enum {
    DMA_SOURCE = 0x00,
    DMA_LENGTH = 0x03,
    DMA_TARGET = 0x05,
    CACHE_PAGE = 0x08,
    PROGRAM_BASE = 0x09,
    CACHE_LOCK = 0x0C,
    PROGRAM_PAGE = 0x0D,
    PROGRAM_COUNTER = 0x0F,
    WAIT_STATES = 0x10,
    STATUS_FIRST = 0x13,
    STATUS_LAST = 0x1F,
};

static uint32_t data_rom[1024];

static uint32_t table_value(double value) {
    double whole = floor(value + EXACT);
    return whole > (double)WORD ? WORD : (uint32_t)whole;
}

static void build_data_rom(void) {
    data_rom[0] = WORD;
    for (uint32_t i = 1u; i < 256u; i++) {
        data_rom[i] = SIGN / i;
    }
    for (uint32_t i = 0u; i < 256u; i++) {
        data_rom[0x100u + i] = table_value(0x100000 * sqrt((double)i));
    }
    for (uint32_t i = 0u; i < 128u; i++) {
        double part = i / 128.0;
        data_rom[0x200u + i] = table_value(0x1000000 * sin(part * HALF_PI));
        data_rom[0x280u + i] = table_value(0x800000 / HALF_PI * asin(part));
        data_rom[0x300u + i] = table_value(0x10000 * tan(part * HALF_PI));
        data_rom[0x380u + i] = table_value(0x1000000 * cos(part * HALF_PI));
    }
}

void cx4_init(Cx4 *chip, const uint8_t *rom, uint32_t rom_size) {
    memset(chip, 0, sizeof(*chip));
    chip->rom = rom;
    chip->rom_size = rom_size;
    chip->cache_tag[0] = NO_TAG;
    chip->cache_tag[1] = NO_TAG;
    chip->ports[WAIT_STATES] = 0x33u;
    build_data_rom();
}

static uint32_t port_value(const Cx4 *chip, uint32_t first, uint32_t bytes) {
    uint32_t value = 0u;
    for (uint32_t i = 0u; i < bytes; i++) {
        value |= (uint32_t)chip->ports[first + i] << (i * 8u);
    }
    return value;
}

static uint32_t rom_clocks(const Cx4 *chip) {
    return 1u + ((chip->ports[WAIT_STATES] >> 4) & 7u);
}

static uint32_t ram_clocks(const Cx4 *chip) {
    return 1u + (chip->ports[WAIT_STATES] & 7u);
}

static void mark(const Cx4 *chip, uint32_t address, uint8_t how) {
    uint32_t offset = ((address & 0x7F0000u) >> 1) | (address & 0x7FFFu);
    if (chip->seen && (address & 0x8000u) && offset < chip->rom_size) {
        chip->seen[offset] |= how;
    }
}

static bool is_ram(uint32_t address) {
    return (address & 0x40E000u) == 0x6000u && (address & 0xFFFu) < CX4_RAM_BYTES;
}

static uint8_t bus_read(const Cx4 *chip, uint32_t address) {
    if (is_ram(address)) {
        return chip->ram[address & 0xFFFu];
    }
    if ((address & 0x8000u) == 0u) {
        return 0u;
    }
    uint32_t offset = ((address & 0x7F0000u) >> 1) | (address & 0x7FFFu);
    return offset < chip->rom_size ? chip->rom[offset] : 0u;
}

static void bus_write(Cx4 *chip, uint32_t address, uint8_t value) {
    if (is_ram(address)) {
        chip->ram[address & 0xFFFu] = value;
    }
}

static void load_page(Cx4 *chip, uint8_t which) {
    uint32_t tag = (port_value(chip, PROGRAM_BASE, 3u) + chip->page * PAGE_BYTES) & WORD;
    chip->cache_page = which;
    if (chip->cache_tag[which] == tag) {
        return;
    }
    for (uint32_t i = 0u; i < CX4_PAGE_WORDS; i++) {
        uint32_t at = tag + i * 2u;
        chip->cache[which][i] = (uint16_t)(bus_read(chip, at) | (bus_read(chip, at + 1u) << 8));
    }
    chip->cache_tag[which] = tag;
    chip->clocks -= (int64_t)PAGE_BYTES * rom_clocks(chip);
}

static bool find_page(Cx4 *chip) {
    uint32_t tag = (port_value(chip, PROGRAM_BASE, 3u) + chip->page * PAGE_BYTES) & WORD;
    uint8_t other = chip->cache_page ^ 1u;
    if (chip->cache_tag[chip->cache_page] == tag) {
        return true;
    }
    if (chip->cache_tag[other] == tag) {
        chip->cache_page = other;
        return true;
    }
    uint8_t locks = chip->ports[CACHE_LOCK];
    if ((locks >> other) & 1u) {
        other ^= 1u;
    }
    if ((locks >> other) & 1u) {
        return false;
    }
    load_page(chip, other);
    return true;
}

static void start_dma(Cx4 *chip) {
    uint32_t source = port_value(chip, DMA_SOURCE, 3u);
    uint32_t length = port_value(chip, DMA_LENGTH, 2u);
    uint32_t target = port_value(chip, DMA_TARGET, 3u);
    for (uint32_t i = 0u; i < length; i++) {
        mark(chip, source + i, CX4_SEEN_DATA);
        bus_write(chip, target + i, bus_read(chip, source + i));
    }
    chip->dma_clocks = length * (rom_clocks(chip) + ram_clocks(chip));
}

static bool is_busy(const Cx4 *chip) {
    return chip->running || chip->dma_clocks != 0u || chip->clocks < 0;
}

uint8_t cx4_read(const Cx4 *chip, uint16_t address) {
    uint32_t at = address & 0xFFFu;
    if (at < CX4_RAM_BYTES) {
        return chip->ram[at];
    }
    at &= 0x3FFu;
    if (at >= 0x380u && at < 0x3B0u) {
        uint32_t byte = at - 0x380u;
        return (uint8_t)(chip->general[byte / 3u] >> (byte % 3u * 8u));
    }
    if (at < 0x340u || at >= 0x380u) {
        return 0u;
    }
    at -= 0x340u;
    if (at >= STATUS_FIRST && at <= STATUS_LAST) {
        return is_busy(chip) ? 0x40u : 0u;
    }
    return chip->ports[at];
}

void cx4_write(Cx4 *chip, uint16_t address, uint8_t value) {
    uint32_t at = address & 0xFFFu;
    if (at < CX4_RAM_BYTES) {
        chip->ram[at] = value;
        return;
    }
    at &= 0x3FFu;
    if (at >= 0x380u && at < 0x3B0u) {
        uint32_t byte = at - 0x380u;
        uint32_t shift = byte % 3u * 8u;
        uint32_t *reg = &chip->general[byte / 3u];
        *reg = (*reg & ~(0xFFu << shift)) | ((uint32_t)value << shift);
        return;
    }
    if (at < 0x340u || at >= 0x380u) {
        return;
    }
    at -= 0x340u;
    chip->ports[at] = value;
    if (chip->running) {
        return;
    }
    if (at == DMA_TARGET + 2u) {
        start_dma(chip);
    } else if (at == CACHE_PAGE) {
        chip->page = (uint16_t)(port_value(chip, PROGRAM_PAGE, 2u) & 0x7FFFu);
        load_page(chip, value & 1u);
    } else if (at == PROGRAM_COUNTER) {
        chip->page = (uint16_t)(port_value(chip, PROGRAM_PAGE, 2u) & 0x7FFFu);
        chip->pc = value;
        chip->running = true;
    }
}

static uint32_t read_register(Cx4 *chip, uint32_t number) {
    static const uint32_t constants[16] = {
        0x000000u, 0xFFFFFFu, 0x00FF00u, 0xFF0000u, 0x00FFFFu, 0xFFFF00u, 0x800000u, 0x7FFFFFu,
        0x008000u, 0x007FFFu, 0xFF7FFFu, 0xFFFF7Fu, 0x010000u, 0xFEFFFFu, 0x000100u, 0x00FEFFu,
    };
    if (number >= 0x60u) {
        return chip->general[number & 15u];
    }
    if (number >= 0x50u) {
        return constants[number & 15u];
    }
    switch (number) {
        case 0x01: return (uint32_t)(chip->product >> 24) & WORD;
        case 0x02: return (uint32_t)chip->product & WORD;
        case 0x03: return chip->bus_data;
        case 0x08: return chip->rom_latch;
        case 0x0C: return chip->ram_latch;
        case 0x13: return chip->bus_address;
        case 0x1C: return chip->ram_pointer;
        case 0x20: return chip->pc;
        case 0x28: return chip->page_register;
        case 0x2E:
        case 0x2F:
            chip->bus_wait = rom_clocks(chip);
            mark(chip, chip->bus_address, CX4_SEEN_DATA);
            return bus_read(chip, chip->bus_address);
        default: return 0u;
    }
}

static void write_register(Cx4 *chip, uint32_t number, uint32_t value) {
    if (number >= 0x60u) {
        chip->general[number & 15u] = value;
        return;
    }
    switch (number) {
        case 0x01: chip->product = (chip->product & WORD) | ((uint64_t)value << 24); break;
        case 0x02: chip->product = (chip->product & ~(uint64_t)WORD) | value; break;
        case 0x03: chip->bus_data = value; break;
        case 0x08: chip->rom_latch = value; break;
        case 0x0C: chip->ram_latch = value; break;
        case 0x13: chip->bus_address = value; break;
        case 0x1C: chip->ram_pointer = value; break;
        case 0x20: chip->pc = (uint8_t)value; break;
        case 0x28: chip->page_register = (uint16_t)(value & 0x7FFFu); break;
        case 0x2E:
        case 0x2F: chip->bus_wait = rom_clocks(chip); bus_write(chip, chip->bus_address, (uint8_t)chip->bus_data); break;
        default: break;
    }
}

static uint32_t set_nz(Cx4 *chip, uint32_t value) {
    value &= WORD;
    chip->n = (value & SIGN) != 0u;
    chip->z = value == 0u;
    return value;
}

static uint32_t add(Cx4 *chip, uint32_t left, uint32_t right) {
    uint32_t sum = left + right;
    chip->c = sum > WORD;
    chip->v = ((left ^ sum) & (right ^ sum) & SIGN) != 0u;
    return set_nz(chip, sum);
}

static uint32_t subtract(Cx4 *chip, uint32_t left, uint32_t right) {
    uint32_t difference = left - right;
    chip->c = left >= right;
    chip->v = ((left ^ right) & (left ^ difference) & SIGN) != 0u;
    return set_nz(chip, difference);
}

static int32_t extend(uint32_t value, uint32_t bits) {
    uint32_t top = 1u << (bits - 1u);
    value &= (top << 1) - 1u;
    return (int32_t)(value ^ top) - (int32_t)top;
}

static uint32_t shift(Cx4 *chip, uint32_t kind, uint32_t count) {
    count &= 31u;
    if (count > 24u) {
        count = 0u;
    }
    switch (kind) {
        case 0: return set_nz(chip, chip->a >> count);
        case 1: return set_nz(chip, (uint32_t)(extend(chip->a, 24u) >> count));
        case 2: return set_nz(chip, (chip->a >> count) | (chip->a << (24u - count)));
        default: return set_nz(chip, chip->a << count);
    }
}

static bool condition(const Cx4 *chip, uint32_t which) {
    const bool conditions[] = { false, false, true, chip->z, chip->c, chip->n, chip->v, false };
    return conditions[which & 7u];
}

static void jump(Cx4 *chip, uint16_t word) {
    if (word & 0x200u) {
        chip->page = chip->page_register;
    }
    chip->pc = (uint8_t)word;
    chip->clocks -= 2;
}

static void call(Cx4 *chip, uint16_t word) {
    memmove(&chip->stack[1], &chip->stack[0], sizeof(chip->stack) - sizeof(chip->stack[0]));
    chip->stack[0] = ((uint32_t)chip->page << 8) | chip->pc;
    jump(chip, word);
}

static void go_back(Cx4 *chip) {
    chip->page = (uint16_t)(chip->stack[0] >> 8);
    chip->pc = (uint8_t)chip->stack[0];
    memmove(&chip->stack[0], &chip->stack[1], sizeof(chip->stack) - sizeof(chip->stack[0]));
    chip->clocks -= 2;
}

static void move_pc(Cx4 *chip) {
    if (++chip->pc != 0u) {
        return;
    }
    if (chip->cache_page != 0u) {
        chip->running = false;
        return;
    }
    chip->page = chip->page_register;
    if ((chip->ports[CACHE_LOCK] & 2u) == 0u) {
        load_page(chip, 1u);
    }
}

static void skip(Cx4 *chip, uint16_t word) {
    const bool seen[] = { chip->v, chip->c, chip->z, chip->n };
    if (seen[(word >> 8) & 3u] == ((word & 1u) != 0u)) {
        move_pc(chip);
        chip->clocks--;
    }
}

static uint8_t *ram_byte(Cx4 *chip, uint16_t word) {
    uint32_t at = ((word & 0x400u) ? chip->ram_pointer + (word & 0xFFu) : chip->a) & 0xFFFu;
    return &chip->ram[at < CX4_RAM_BYTES ? at : at - 0x400u];
}

static void load(Cx4 *chip, uint16_t word, uint32_t value) {
    switch ((word >> 8) & 3u) {
        case 0: chip->a = value; break;
        case 1: chip->bus_data = value; break;
        case 2: chip->bus_address = value; break;
        default: chip->page_register = (uint16_t)(value & 0x7FFFu); break;
    }
}

static void read_ram(Cx4 *chip, uint16_t word) {
    uint32_t which = (word >> 8) & 3u;
    if (which < 3u) {
        chip->ram_latch = (chip->ram_latch & ~(0xFFu << (which * 8u))) | ((uint32_t)*ram_byte(chip, word) << (which * 8u));
    }
}

static void write_ram(Cx4 *chip, uint16_t word) {
    uint32_t which = (word >> 8) & 3u;
    if (which < 3u) {
        *ram_byte(chip, word) = (uint8_t)(chip->ram_latch >> (which * 8u));
    }
}

static void multiply(Cx4 *chip, int32_t value) {
    chip->product = (uint64_t)((int64_t)extend(chip->a, 24u) * value) & 0xFFFFFFFFFFFFu;
}

static void set_half_page(Cx4 *chip, uint16_t word) {
    if ((word & 0x300u) == 0u) {
        chip->page_register = (uint16_t)((chip->page_register & 0x7F00u) | (word & 0xFFu));
    } else if ((word & 0x300u) == 0x100u) {
        chip->page_register = (uint16_t)((chip->page_register & 0xFFu) | ((word & 0x7Fu) << 8));
    }
}

static void clear(Cx4 *chip) {
    chip->a = 0u;
    chip->page_register = 0u;
    chip->ram_latch = 0u;
    chip->ram_pointer = 0u;
}

static void execute(Cx4 *chip, uint16_t word) {
    static const uint8_t shifts[4] = { 0u, 1u, 8u, 16u };
    uint32_t group = word >> 10;
    bool immediate = (group & 1u) != 0u;
    uint32_t left = (chip->a << shifts[(word >> 8) & 3u]) & WORD;
    uint32_t number = word & 0x7Fu;
    uint32_t byte = word & 0xFFu;
#define OPERAND (immediate ? byte : read_register(chip, number))
    switch (group) {
        case 0x02: case 0x03: case 0x04: case 0x05: case 0x06:
            if (condition(chip, group)) {
                jump(chip, word);
            }
            break;
        case 0x07: chip->clocks -= chip->bus_wait; chip->bus_wait = 0u; break;
        case 0x09: skip(chip, word); break;
        case 0x0A: case 0x0B: case 0x0C: case 0x0D: case 0x0E:
            if (condition(chip, group - 8u)) {
                call(chip, word);
            }
            break;
        case 0x0F: go_back(chip); break;
        case 0x10: chip->bus_address = (chip->bus_address + 1u) & WORD; break;
        case 0x12: case 0x13: subtract(chip, OPERAND, left); break;
        case 0x14: case 0x15: subtract(chip, left, OPERAND); break;
        case 0x16:
            if ((word & 0x300u) == 0x100u) {
                chip->a = set_nz(chip, (uint32_t)extend(chip->a, 8u));
            } else if ((word & 0x300u) == 0x200u) {
                chip->a = set_nz(chip, (uint32_t)extend(chip->a, 16u));
            }
            break;
        case 0x18: case 0x19: load(chip, word, OPERAND); break;
        case 0x1A: case 0x1B: read_ram(chip, word); break;
        case 0x1C: chip->rom_latch = data_rom[chip->a & 0x3FFu]; break;
        case 0x1D: chip->rom_latch = data_rom[word & 0x3FFu]; break;
        case 0x1F: set_half_page(chip, word); break;
        case 0x20: case 0x21: chip->a = add(chip, left, OPERAND); break;
        case 0x22: case 0x23: chip->a = subtract(chip, OPERAND, left); break;
        case 0x24: case 0x25: chip->a = subtract(chip, left, OPERAND); break;
        case 0x26: multiply(chip, extend(read_register(chip, number), 24u)); break;
        case 0x27: multiply(chip, (int32_t)byte); break;
        case 0x28: case 0x29: chip->a = set_nz(chip, ~left ^ OPERAND); break;
        case 0x2A: case 0x2B: chip->a = set_nz(chip, left ^ OPERAND); break;
        case 0x2C: case 0x2D: chip->a = set_nz(chip, left & OPERAND); break;
        case 0x2E: case 0x2F: chip->a = set_nz(chip, left | OPERAND); break;
        case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37:
            chip->a = shift(chip, (group - 0x30u) >> 1, OPERAND);
            break;
        case 0x38: write_register(chip, number, (word & 0x100u) ? chip->bus_data : chip->a); break;
        case 0x3A: case 0x3B: write_ram(chip, word); break;
        case 0x3C: {
            uint32_t *reg = &chip->general[word & 15u];
            uint32_t old = chip->a;
            chip->a = *reg;
            *reg = old;
            break;
        }
        case 0x3E: clear(chip); break;
        case 0x3F: chip->running = false; break;
        default: break;
    }
#undef OPERAND
}

static void step(Cx4 *chip) {
    if (!find_page(chip)) {
        chip->running = false;
        return;
    }
    uint16_t word = chip->cache[chip->cache_page][chip->pc];
    mark(chip, chip->cache_tag[chip->cache_page] + chip->pc * 2u, CX4_SEEN_CODE);
    mark(chip, chip->cache_tag[chip->cache_page] + chip->pc * 2u + 1u, CX4_SEEN_CODE);
    move_pc(chip);
    execute(chip, word);
    chip->clocks--;
}

void cx4_run(Cx4 *chip, uint32_t clocks) {
    chip->clocks += clocks;
    while (chip->clocks > 0) {
        if (chip->dma_clocks != 0u) {
            uint32_t part = chip->clocks < chip->dma_clocks ? (uint32_t)chip->clocks : chip->dma_clocks;
            chip->dma_clocks -= part;
            chip->clocks -= part;
        } else if (chip->running) {
            step(chip);
        } else {
            chip->clocks = 0;
        }
    }
}
