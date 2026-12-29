#include "engine/hardware.h"

#define FADE_STEP 0x0000u
#define FADE_OLD_COLOUR 0x08C4u
#define FADE_NEW_COLOUR 0x08C6u
#define PALETTE_LINE_SHIFT 5u
#define FULL_BRIGHTNESS 0x0Fu
#define SCREEN_OFF 0x80u

ROUTINE(save_fade_palette) {
    uint16_t first = (uint16_t)((g->a & 0xFFu) << PALETTE_LINE_SHIFT);
    uint32_t at = 0u;
    set_ram16(g, WRAM_FADE_PALETTE_INDEX, first);
    do {
        set_ram16(g, WRAM_FADE_PALETTE + at, ram16(g, WRAM_PALETTE + first + at));
        at += 2u;
    } while (at != g->y);
}

ROUTINE(fade_palette_long) {
    uint16_t bytes = g->y;
    set_ram16(g, WRAM_FADE_PALETTE_AMOUNT, g->a & 0xFFu);
    g->x = ram16(g, WRAM_FADE_PALETTE_INDEX);
    g->y = 0u;
    do {
        g->a = ram16(g, WRAM_FADE_PALETTE + g->y);
        fade_colour(g);
        set_ram16(g, WRAM_PALETTE + g->x, g->a);
        g->x = (uint16_t)(g->x + 2u);
        g->y = (uint16_t)(g->y + 2u);
    } while (g->y != bytes);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
}

static uint16_t fade_channel(const Game *g, uint16_t channel) {
    uint16_t left = (uint16_t)((ram16(g, FADE_OLD_COLOUR) & channel) - ram16(g, FADE_STEP));
    return left < 0x8000u ? left : 0u;
}

ROUTINE(fade_colour) {
    set_ram16(g, FADE_OLD_COLOUR, g->a);
    set_ram16(g, FADE_STEP, ram16(g, WRAM_FADE_PALETTE_AMOUNT));
    set_ram16(g, FADE_NEW_COLOUR, fade_channel(g, 0x001Fu));
    fade_colour_next_channel(g);
    set_ram16(g, FADE_NEW_COLOUR, ram16(g, FADE_NEW_COLOUR) | fade_channel(g, 0x03E0u));
    fade_colour_next_channel(g);
    g->a = ram16(g, FADE_NEW_COLOUR) | fade_channel(g, 0x7C00u);
}

ROUTINE(fade_colour_next_channel) {
    set_ram16(g, FADE_STEP, (uint16_t)(ram16(g, FADE_STEP) << 5));
}

ROUTINE(screen_off) {
    uint8_t level = ram8(g, WRAM_BRIGHTNESS) | SCREEN_OFF;
    if ((reg_read8(g, RDNMI) & 0x80u) != 0u) {
        reg_read8(g, RDNMI);
    }
    reg_write8(g, INIDISP, level);
    set_ram8(g, WRAM_BRIGHTNESS, level);
}

ROUTINE(screen_on) {
    set_ram8(g, WRAM_BRIGHTNESS, FULL_BRIGHTNESS);
}

ROUTINE(nmi_on) {
    set_a8(g, ram8(g, WRAM_NMITIMEN) | NMI_ON);
    reg_write8(g, NMITIMEN, (uint8_t)g->a);
}

ROUTINE(nmi_off) {
    reg_write8(g, NMITIMEN, ram8(g, WRAM_NMITIMEN) & PAD_READ_ON);
}
