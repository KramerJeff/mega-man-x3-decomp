#ifndef MMX3_CX4_H
#define MMX3_CX4_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CX4_RAM_BYTES 0xC00u
#define CX4_PAGE_WORDS 256u
#define CX4_SEEN_CODE 1u
#define CX4_SEEN_DATA 2u
#define CX4_STACK_LEVELS 8u

typedef struct {
    const uint8_t *rom;
    uint32_t rom_size;
    uint8_t *seen;
    uint8_t ram[CX4_RAM_BYTES];
    uint32_t a;
    uint64_t product;
    uint32_t bus_data;
    uint32_t bus_address;
    uint32_t rom_latch;
    uint32_t ram_latch;
    uint32_t ram_pointer;
    uint32_t general[16];
    uint16_t page_register;
    uint16_t page;
    uint8_t pc;
    uint32_t stack[CX4_STACK_LEVELS];
    bool z;
    bool c;
    bool n;
    bool v;
    bool running;
    uint32_t bus_wait;
    uint32_t dma_clocks;
    int64_t clocks;
    uint16_t cache[2][CX4_PAGE_WORDS];
    uint32_t cache_tag[2];
    uint8_t cache_page;
    uint8_t ports[0x40];
} Cx4;

void cx4_init(Cx4 *chip, const uint8_t *rom, uint32_t rom_size);
uint8_t cx4_read(const Cx4 *chip, uint16_t address);
void cx4_write(Cx4 *chip, uint16_t address, uint8_t value);
void cx4_run(Cx4 *chip, uint32_t clocks);

#endif
