#include "common.h"

#define LEFT_EDGES 0x800u
#define RIGHT_EDGES 0x900u
#define TABLE_LINES 0x100u
#define DRAWN_LINES 0xDFu
#define SCREEN_WIDTH 0x100

typedef struct {
    int32_t left;
    int32_t right;
    int32_t left_slope;
    int32_t right_slope;
} Beam;

static int32_t not_below_zero(int32_t value) {
    return value < 0 ? 0 : value;
}

static void next_line(Beam *beam) {
    beam->left = not_below_zero(fit((int64_t)beam->left + beam->left_slope));
    beam->right = not_below_zero(fit((int64_t)beam->right + beam->right_slope));
}

static uint32_t screen_edge(int32_t place, int32_t camera) {
    int32_t x = fit((int64_t)(place >> 8) - camera);
    if (x < 0) {
        return 0u;
    }
    return x < SCREEN_WIDTH ? (uint32_t)x : 0xFFu;
}

static bool is_off_screen(const Beam *beam, uint32_t camera) {
    uint32_t screen_left = word24((uint64_t)camera << 8);
    uint32_t screen_right = word24((uint64_t)(camera + SCREEN_WIDTH) << 8);
    if (screen_left >= (uint32_t)beam->left) {
        return screen_left >= (uint32_t)beam->right;
    }
    return (uint32_t)beam->left >= screen_right;
}

static void set_window(Chip *c, uint32_t line, uint32_t left, uint32_t right) {
    set_ram8(c, LEFT_EDGES + line, left);
    set_ram8(c, RIGHT_EDGES + line, right);
}

static void blank_line(Chip *c, uint32_t line) {
    set_window(c, line, 0xFFu, 0u);
}

CHIP_JOB(cx4_light_beam, 0u) {
    int32_t camera_x = chip_signed(c->r[0]);
    uint32_t start_line = word24((int64_t)c->r[3] - c->r[1]);
    uint32_t line = 0u;
    Beam beam = {
        .left = fit((int64_t)c->r[2] << 8),
        .left_slope = tangent(c->r[4]) >> 8,
        .right_slope = tangent(c->r[5]) >> 8,
    };
    beam.right = fit((int64_t)beam.left + c->r[6]);
    if (c->r[3] < c->r[1]) {
        int32_t lines_above = fit(-(int64_t)start_line);
        do {
            next_line(&beam);
        } while (--lines_above >= 0);
    } else if (start_line != 0u) {
        for (; line <= start_line && line < DRAWN_LINES; line++) {
            blank_line(c, line);
        }
    }
    for (; line < DRAWN_LINES; line++) {
        next_line(&beam);
        if (is_off_screen(&beam, c->r[0])) {
            blank_line(c, line);
        } else {
            set_window(c, line, screen_edge(beam.left, camera_x), screen_edge(beam.right, camera_x));
        }
    }
    for (; line < TABLE_LINES; line++) {
        blank_line(c, line);
    }
}
