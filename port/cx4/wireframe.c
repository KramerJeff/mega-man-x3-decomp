#include "common.h"

#define PICTURE 0x300u
#define PICTURE_CENTRE 0x30
#define TILE_BYTES 16u
#define TILE_ROW_BYTES 0xC0u
#define POINT_BANK 0x080000u
#define SAME_POINT 0xFFFFu
#define WHOLE_STEP 0x100
#define DROPPED_STEP_BITS 15u

enum {
    START_X = 0x280,
    START_Y = 0x283,
    END_X = 0x286,
    END_Y = 0x289,
    FIRST_SINE = 0x28C,
    FIRST_COSINE = 0x28F,
    SECOND_SINE = 0x292,
    LINES_LEFT = 0x295,
};

static uint32_t read_big16(const Chip *c, uint32_t address) {
    return ((uint32_t)bus8(c, address) << 8) | bus8(c, address + 1u);
}

static int32_t read_coordinate(const Chip *c, uint32_t address) {
    return chip_signed(read_big16(c, address) << 8);
}

static void place_point(Chip *c, uint32_t number, const Turn turns[3], uint32_t x_at, uint32_t y_at) {
    uint32_t address = POINT_BANK | number;
    int32_t centre_depth = chip_signed(c->r[12]);
    int32_t scale = chip_signed(c->r[5]);
    Point point = {
        read_coordinate(c, address),
        read_coordinate(c, address + 2u),
        fit((int64_t)read_coordinate(c, address + 4u) - centre_depth),
    };
    turn_point(&point, turns);
    set_ram8(c, y_at, (uint32_t)(PICTURE_CENTRE + scaled(point.y, scale, 24u)));
    set_ram8(c, x_at, (uint32_t)(PICTURE_CENTRE + scaled(point.x, scale, 24u)));
}

static void keep_turns(Chip *c, const Turn turns[3]) {
    set_ram24(c, FIRST_SINE, (uint32_t)turns[0].sine);
    set_ram24(c, FIRST_COSINE, (uint32_t)turns[0].cosine);
    set_ram24(c, SECOND_SINE, (uint32_t)turns[1].sine);
}

static void take_turns_back(const Chip *c, Turn turns[3]) {
    turns[0].sine = chip_signed(ram24(c, FIRST_SINE));
    turns[0].cosine = chip_signed(ram24(c, FIRST_COSINE));
    turns[1].sine = chip_signed(ram24(c, SECOND_SINE));
}

static void draw_dot(Chip *c, uint32_t x, uint32_t y, uint32_t colour) {
    uint32_t tile = PICTURE + (y >> 11) * TILE_ROW_BYTES + ((x >> 11) & 0x1Fu) * TILE_BYTES;
    uint32_t line = tile + ((y >> 8) & 7u) * 2u;
    set_ram16(c, line, ram16(c, line) | (colour >> ((x >> 8) & 7u)));
}

static void draw_line(Chip *c, uint32_t colour) {
    uint32_t from_x = ram8(c, START_X);
    uint32_t from_y = ram8(c, START_Y);
    uint32_t to_x = ram8(c, END_X);
    uint32_t to_y = ram8(c, END_Y);
    uint32_t across = gap(from_x, to_x);
    uint32_t down = gap(from_y, to_y);
    bool is_steep = down >= across;
    int32_t x_step = is_steep ? minor_step(across, down, DROPPED_STEP_BITS) : WHOLE_STEP;
    int32_t y_step = is_steep ? WHOLE_STEP : minor_step(down, across, DROPPED_STEP_BITS);
    uint32_t x = from_x << 8;
    uint32_t y = from_y << 8;
    if (from_x >= to_x) {
        x_step = -x_step;
    }
    if (from_y >= to_y) {
        y_step = -y_step;
    }
    for (uint32_t i = 0u; i <= (is_steep ? down : across); i++) {
        draw_dot(c, x, y, colour);
        x = word24((int64_t)x + x_step);
        y = word24((int64_t)y + y_step);
    }
}

static uint32_t colour_dots(uint8_t colour) {
    return ((colour & 1u) ? 0x80u : 0u) | ((colour & 2u) ? 0x8000u : 0u);
}

static void draw_model(Chip *c) {
    Turn turns[3] = {turn_from_byte(c->r[2]), turn_from_byte(c->r[2] >> 8), turn_from_byte(c->r[2] >> 16)};
    uint32_t line = c->r[0];
    uint32_t left;
    do {
        uint32_t start = read_big16(c, line);
        if (start == SAME_POINT) {
            set_ram8(c, START_X, ram8(c, END_X));
            set_ram8(c, START_Y, ram8(c, END_Y));
        } else {
            place_point(c, start, turns, START_X, START_Y);
        }
        place_point(c, read_big16(c, line + 2u), turns, END_X, END_Y);
        keep_turns(c, turns);
        draw_line(c, colour_dots(bus8(c, line + 4u)));
        take_turns_back(c, turns);
        line += 5u;
        left = (ram8(c, LINES_LEFT) - 1u) & 0xFFu;
        set_ram8(c, LINES_LEFT, left);
    } while (left != 0u);
}

CHIP_JOB(cx4_draw_wireframe, 0u) {
    draw_model(c);
}

CHIP_JOB(cx4_clear_and_draw_wireframe, 0u) {
    for (uint32_t at = PICTURE; at < CHIP_RAM_BYTES; at++) {
        set_ram8(c, at, 0u);
    }
    draw_model(c);
}
