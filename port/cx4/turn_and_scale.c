#include "common.h"

#define PICTURE 0x600u
#define TILE_BYTES 32u
#define FULL_SIZE 0x1000
#define TILES_SIDE 48u
#define TILES_STRIDE 0x100u
#define TILES_TARGET 0x600u
#define TILES_ROWS 24u
#define SCALED_BYTES 0x600u

static const uint32_t plane_offsets[4] = {0x00u, 0x01u, 0x10u, 0x11u};

static uint32_t picture_colour(const Chip *c, uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
    uint32_t pixel;
    uint8_t pair;
    if (x >= width || y >= height) {
        return 0u;
    }
    pixel = x + y * width;
    pair = ram8(c, word24(PICTURE * 2u + pixel) / 2u);
    return (pixel & 1u) ? pair >> 4 : pair & 15u;
}

static uint32_t tile_line(uint32_t column, uint32_t row, uint32_t stride) {
    return (row & 0xFFu) / 8u * stride + (column & 0xFFu) / 8u * TILE_BYTES + row % 8u * 2u;
}

static void push_pixel(Chip *c, uint32_t line, uint32_t colour) {
    for (uint32_t plane = 0u; plane < 4u; plane++) {
        uint32_t at = line + plane_offsets[plane];
        set_ram8(c, at, ((uint32_t)ram8(c, at) << 1) | ((colour >> plane) & 1u));
    }
}

static void draw_turned(Chip *c, Turn turn, int32_t scale_x, int32_t scale_y, uint32_t stride) {
    int32_t centre_x = chip_signed(c->r[1]);
    int32_t centre_y = chip_signed(c->r[2]);
    uint32_t width = c->r[3];
    uint32_t height = c->r[4];
    uint32_t row = c->r[7] & 0xFFu;
    uint32_t rows = c->r[7] >> 8;
    do {
        int32_t down = fit((int64_t)row - centre_y);
        uint32_t column = 0u;
        do {
            int32_t across = fit((int64_t)column - centre_x);
            int32_t turned_x = fit((int64_t)across * turn.cosine - (int64_t)down * turn.sine);
            int32_t turned_y = fit((int64_t)across * turn.sine + (int64_t)down * turn.cosine);
            uint32_t x = word24((int64_t)scaled(turned_x, scale_x, 24u) + centre_x);
            uint32_t y = word24((int64_t)scaled(turned_y, scale_y, 24u) + centre_y);
            push_pixel(c, tile_line(column, row, stride), picture_colour(c, x, y, width, height));
            column = word24(column + 1u);
        } while (column != width);
        row++;
        rows = word24((int64_t)rows - 1);
    } while (rows != 0u);
}

static int32_t whole_quarter(int32_t part) {
    return part < 0 ? -FULL_SIZE : FULL_SIZE;
}

CHIP_JOB(cx4_rotate_scale_sprite, 0u) {
    Turn turn = turn_from_step(c->r[0], 12u);
    if (c->r[0] % 0x100u == 0u) {
        turn.cosine = whole_quarter(turn.cosine);
    } else if (c->r[0] % 0x80u == 0u) {
        turn.sine = whole_quarter(turn.sine);
    }
    draw_turned(c, turn, chip_signed(c->r[5]), chip_signed(c->r[6]), c->r[3] * 4u);
}

CHIP_JOB(cx4_rotate_sprite, 0u) {
    draw_turned(c, turn_from_step(c->r[0], 12u), FULL_SIZE, FULL_SIZE, 0x100u);
}

static uint32_t scale_from(uint32_t place, uint32_t centre, uint32_t scale, uint32_t fraction_bits) {
    int32_t offset = fit((int64_t)place - centre);
    return word24((fit((int64_t)offset * chip_signed(scale)) >> fraction_bits) + (int64_t)centre);
}

static bool is_inside(uint32_t place, uint32_t size) {
    return chip_signed(place) >= 0 && place < size;
}

CHIP_JOB(cx4_scale_sprite, 0u) {
    uint32_t width = c->r[3];
    uint32_t height = c->r[4];
    uint32_t row = 0u;
    for (uint32_t at = 0u; at < SCALED_BYTES; at++) {
        set_ram8(c, at, 0u);
    }
    do {
        uint32_t y = scale_from(row, c->r[1], c->r[5], 8u);
        uint32_t column = 0u;
        do {
            uint32_t x = scale_from(column, c->r[0], c->r[2], 8u);
            if (is_inside(x, width) && is_inside(y, height)) {
                push_pixel(c, tile_line(x, y, width * 4u), picture_colour(c, column, row, width, height));
            }
            column++;
        } while (column < width);
        row++;
    } while (row < height);
}

CHIP_JOB(cx4_scale_tiles, 0u) {
    uint32_t first_row = c->r[3];
    uint32_t planes[4] = {c->r[12], c->r[13], c->r[14], c->r[15]};
    uint32_t loaded_line = 0u;
    if (first_row != 0u) {
        for (uint32_t at = TILES_TARGET; at < CHIP_RAM_BYTES; at++) {
            set_ram8(c, at, 0u);
        }
    }
    for (uint32_t i = TILES_ROWS; i-- > 0u;) {
        uint32_t row = word24(first_row + i);
        uint32_t y = scale_from(row, c->r[1], c->r[2], 16u);
        for (uint32_t column = TILES_SIDE; column-- > 0u;) {
            uint32_t x = scale_from(column, c->r[0], c->r[2], 16u);
            uint32_t target = TILES_TARGET + row / 8u * TILES_STRIDE + column / 8u * TILE_BYTES + row % 8u * 2u;
            uint32_t source = y / 8u * TILES_STRIDE + x / 8u * TILE_BYTES + y % 8u * 2u;
            if (x >= TILES_SIDE || y >= TILES_SIDE) {
                continue;
            }
            if (source != loaded_line) {
                loaded_line = source;
                for (uint32_t plane = 0u; plane < 4u; plane++) {
                    planes[plane] = ram8(c, source + plane_offsets[plane]);
                }
            }
            for (uint32_t plane = 0u; plane < 4u; plane++) {
                uint32_t at = target + plane_offsets[plane];
                uint32_t dot = (planes[plane] >> (7u - x % 8u)) & 1u;
                set_ram8(c, at, ram8(c, at) | (dot << (7u - column % 8u)));
            }
        }
    }
}
