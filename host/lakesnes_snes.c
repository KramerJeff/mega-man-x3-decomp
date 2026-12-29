#include "draw_lines.h"
#include "ppu.h"

bool draw_lines = true;

static void draw_line(Ppu *ppu, int line) {
    if (draw_lines) {
        ppu_runLine(ppu, line);
    }
}

#define ppu_runLine draw_line
#include "snes.c"
