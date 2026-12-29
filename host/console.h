#ifndef MMX3_CONSOLE_H
#define MMX3_CONSOLE_H

#include "board.h"
#include "facts.h"
#include "snes.h"

typedef struct {
    Snes *snes;
    Facts *facts;
    bool is_held;
    uint32_t polls;
} Console;

Console *console_new(const uint8_t *rom, uint32_t rom_size);
void console_free(Console *console);
void console_opcode(Console *console);
void console_frame(Console *console, uint32_t buttons, bool draw);
uint8_t *console_ram(Console *console);
uint16_t *console_vram(Console *console);
uint16_t *console_cgram(Console *console);
uint16_t *console_oam(Console *console);
void console_picture(Console *console, uint8_t *pixels);
uint32_t console_save(Console *console, uint8_t *data);
bool console_load(Console *console, uint8_t *data, uint32_t size);
bool console_log(Console *console);
bool console_write_facts(Console *console, const char *path);

#endif
