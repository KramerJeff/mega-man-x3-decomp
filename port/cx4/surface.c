#include "common.h"

#define PICTURE_BYTES 0xA00u
#define PATTERN 0xA00u
#define HEIGHTS 0xB00u
#define HEIGHT_COUNT 0x80u
#define COLUMNS 129u
#define COLUMN_PIXELS 2u
#define TILE_BYTES 16u
#define TILE_ROW_BYTES 0x200u
#define PATTERN_LINES 8u
#define BASE_HEIGHT 0x10u

typedef struct {
    uint32_t at;
    uint32_t tile;
} Pen;

static void move_down(Pen *pen) {
    pen->at += 2u;
    if (pen->at % TILE_BYTES == 0u) {
        pen->tile += TILE_ROW_BYTES;
        pen->at = pen->tile;
    }
}

static void put_pixels(Chip *c, Pen *pen, uint32_t mask, uint32_t pixels) {
    set_ram16(c, pen->at, (ram16(c, pen->at) & ~mask) | (pixels & mask));
    move_down(pen);
}

static void draw_column(Chip *c, uint32_t x, uint32_t clear_lines) {
    uint32_t mask = (0xC0u >> x % 8u) * 0x101u;
    uint32_t first = x / 8u * TILE_BYTES;
    uint32_t pattern = PATTERN + x / 8u % 2u * TILE_BYTES;
    Pen pen = {first, first};
    for (uint32_t line = 0u; line < clear_lines; line++) {
        put_pixels(c, &pen, mask, 0u);
    }
    for (uint32_t line = 0u; line < PATTERN_LINES; line++) {
        put_pixels(c, &pen, mask, ram16(c, pattern + line * 2u));
    }
}

CHIP_JOB(cx4_draw_surface, 0u) {
    uint32_t place = c->r[1];
    set_ram8(c, HEIGHTS + place, c->r[0]);
    for (uint32_t at = 0u; at < PICTURE_BYTES; at += 2u) {
        set_ram16(c, at, 0xFF00u);
    }
    for (uint32_t column = 0u; column < COLUMNS; column++) {
        uint32_t clear_lines = (ram8(c, HEIGHTS | place) + BASE_HEIGHT) & 0xFFu;
        if (clear_lines != 0u) {
            draw_column(c, column * COLUMN_PIXELS, clear_lines);
        }
        place = (place + 1u) % HEIGHT_COUNT;
    }
}
