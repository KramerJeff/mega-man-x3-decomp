#ifndef MMX3_STEPS_H
#define MMX3_STEPS_H

#include "console.h"

typedef enum { STEP_PLAYED, STEP_LAGGED, STEP_DROPPED } StepKind;

bool console_start_steps(Console *console);
bool console_step(Console *console, uint32_t buttons, uint32_t kind, uint32_t cut);
uint32_t console_pc(const Console *console);

#endif
