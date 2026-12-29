#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "play.h"

ChipTime chip_time(const Snes *snes) {
    return (ChipTime){snes->hPos, snes->vPos, snes->frames, snes->inVblank};
}

void set_chip_time(Snes *snes, const ChipTime *time) {
    snes->hPos = time->h;
    snes->vPos = time->v;
    snes->frames = time->frames;
    snes->inVblank = time->vblank;
    snes->apuCatchupCycles = 0.0;
    snes->inIrq = false;
    snes->cpu->irqWanted = false;
    snes->cpu->nmiWanted = false;
}

void start_in_vblank(Snes *snes) {
    static const ChipTime first = {10u, 226u, 0u, true};
    set_chip_time(snes, &first);
}

void run_sound_to(Snes *snes, uint32_t cycles) {
    int32_t left = (int32_t)(cycles - snes->apu->cycles);
    if (left > 0) {
        apu_runCycles(snes->apu, left);
    }
    snes->apuCatchupCycles = 0.0;
}

bool is_split_tick(const uint8_t *ram) {
    uint32_t target = ram[IRQ_TARGET] | ((uint32_t)ram[IRQ_TARGET + 1u] << 8);
    return target == SPLIT_SCREEN_IRQ && (ram[SPLIT_COUNT] & 1u) == 0u;
}

uint8_t poll_blanking(uint32_t *polls) {
    static const uint8_t phases[] = {0x00u, 0x40u, 0x80u, 0xC0u};
    return phases[(*polls)++ & 3u];
}

void say(char *message, const char *format, ...) {
    size_t used = strlen(message);
    va_list items;
    va_start(items, format);
    vsnprintf(message + used, MESSAGE_BYTES - used, format, items);
    va_end(items);
}
