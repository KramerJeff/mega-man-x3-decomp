#ifndef MMX3_ORIGIN_H
#define MMX3_ORIGIN_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "snes.h"

typedef struct Origin Origin;

Origin *origin_new(const uint8_t *ram);
void origin_free(Origin *origin);
void origin_before(Origin *origin, const Cpu *cpu);
void origin_read(Origin *origin, uint32_t address, uint8_t value);
void origin_write(Origin *origin, uint32_t address, uint8_t value, uint32_t ram_port);
void origin_after(Origin *origin, const Cpu *cpu);
void origin_dma(Origin *origin, const Dma *dma, uint8_t channels, uint32_t ram_port);
bool origin_print(const Origin *origin, FILE *file);

uint32_t place_of(uint32_t address);
uint32_t address_of(uint32_t place);

#endif
