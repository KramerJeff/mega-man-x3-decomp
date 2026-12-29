#ifndef MMX3_FACTS_H
#define MMX3_FACTS_H

#include <stdbool.h>
#include <stdint.h>

#include "snes.h"

typedef struct Facts Facts;

Facts *facts_new(const uint8_t *rom, const uint8_t *ram);
void facts_free(Facts *facts);
uint8_t *facts_cx4(Facts *facts);
void facts_op(Facts *facts, const Cpu *cpu);
void facts_op_done(Facts *facts, const Cpu *cpu);
void facts_read(Facts *facts, uint32_t address, uint8_t value);
void facts_store(Facts *facts, const Snes *snes, uint32_t address, uint8_t value);
bool facts_write(const Facts *facts, const char *path);

#endif
