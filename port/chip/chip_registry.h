#ifndef MMX3_CHIP_REGISTRY_H
#define MMX3_CHIP_REGISTRY_H

#include "chip.h"

typedef struct {
    uint32_t address;
    uint32_t outputs;
    void (*run)(Chip *c);
} ChipEntry;

extern const ChipEntry chip_registry[];
extern const uint32_t chip_registry_count;

#endif
