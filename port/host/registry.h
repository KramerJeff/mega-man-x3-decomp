#ifndef MMX3_REGISTRY_H
#define MMX3_REGISTRY_H

#include "machine.h"

enum { TASK_NONE, TASK_WAITS, TASK_ENDS, TASK_MAY_WAIT };

typedef struct {
    uint32_t address;
    uint8_t m;
    uint8_t x;
    int16_t db;
    uint8_t far_call;
    uint16_t outputs;
    const uint16_t *pages;
    uint32_t page_count;
    uint8_t task;
    uint8_t takes_a;
    uint8_t wide_index;
    void (*run)(Game *g);
} RoutineEntry;

extern const RoutineEntry registry[];
extern const uint32_t registry_count;

#endif
