#include "common.h"

#define POINT_BYTES 16u
#define SCREEN_CENTRE_X 0x80
#define SCREEN_CENTRE_Y 0x50
#define NEAR_DEPTHS 0x100u
#define LINE_COUNT 0xB00u
#define LINE_PAIRS 0xB02u
#define LINE_STEPS 0x600u
#define LINE_BYTES 8u
#define WHOLE_STEP 0x10000
#define DROPPED_STEP_BITS 7u

typedef struct {
    uint32_t steps;
    int32_t x_step;
    int32_t y_step;
} Slope;

static Slope slope_between(uint32_t from_x, uint32_t from_y, uint32_t to_x, uint32_t to_y) {
    uint32_t across = gap(from_x, to_x);
    uint32_t down = gap(from_y, to_y);
    Slope slope;
    if (down >= across) {
        slope = (Slope){down, minor_step(across, down, DROPPED_STEP_BITS), WHOLE_STEP};
    } else {
        slope = (Slope){across, WHOLE_STEP, minor_step(down, across, DROPPED_STEP_BITS)};
    }
    if (from_x >= to_x) {
        slope.x_step = fit(-(int64_t)slope.x_step);
    }
    if (from_y >= to_y) {
        slope.y_step = fit(-(int64_t)slope.y_step);
    }
    return slope;
}

static uint32_t refined_reciprocal(uint32_t value) {
    int32_t guess = (int32_t)(table_at(TABLE_INVERSE + (value >> 8)) >> 8);
    int32_t doubled = guess * 2;
    for (int32_t rounds_left = 2; rounds_left >= 0; rounds_left--) {
        int32_t product = (int32_t)(word24((int64_t)guess * (int32_t)value) >> 1);
        guess = fit((int64_t)doubled - (((int64_t)product * guess) >> 22));
        doubled = (rounds_left - 1) * 2;
    }
    return word24(guess);
}

static int32_t eye_scale(int32_t depth, int32_t eye) {
    uint32_t size = (uint32_t)(depth < 0 ? -depth : depth);
    int32_t scale;
    if (size >= NEAR_DEPTHS) {
        return fit((int64_t)(refined_reciprocal(size) >> 7) * eye);
    }
    scale = fit((int64_t)(table_at(TABLE_INVERSE + size) >> 7) * eye);
    return depth < 0 ? fit(-(int64_t)scale) : scale;
}

static void project_point(Chip *c, uint32_t at, const Turn turns[3], int32_t centre_depth, int32_t eye) {
    int32_t centre_z = centre_depth * 0x100;
    Point point = {
        chip_signed(ram24(c, at)),
        chip_signed(ram24(c, at + 4u)),
        fit((int64_t)chip_signed(ram24(c, at + 8u)) - centre_z),
    };
    int32_t scale;
    turn_point(&point, turns);
    point.z = fit((int64_t)point.z + centre_z);
    scale = eye_scale(point.z >> 8, eye);
    set_ram8(c, at, (uint32_t)point.x);
    set_ram16(c, at + 1u, (uint32_t)(scaled(point.x, scale, 24u) + SCREEN_CENTRE_X));
    set_ram8(c, at + 4u, (uint32_t)point.y);
    set_ram16(c, at + 5u, (uint32_t)(scaled(point.y, scale, 24u) + SCREEN_CENTRE_Y));
    set_ram8(c, at + 8u, (uint32_t)point.z);
    set_ram16(c, at + 9u, (uint32_t)((point.z >> 8) - eye));
}

static void build_lines(Chip *c) {
    uint32_t pair = LINE_PAIRS;
    uint32_t out = LINE_STEPS;
    uint32_t left = ram8(c, LINE_COUNT);
    do {
        uint32_t from = ram8(c, pair) * POINT_BYTES;
        uint32_t to = ram8(c, pair + 1u) * POINT_BYTES;
        Slope slope = slope_between(ram8(c, from + 1u), ram8(c, from + 5u), ram8(c, to + 1u), ram8(c, to + 5u));
        set_ram8(c, out, slope.steps + 1u);
        set_ram24(c, out + 1u, (uint32_t)slope.x_step);
        set_ram24(c, out + 4u, (uint32_t)slope.y_step);
        pair += 2u;
        out += LINE_BYTES;
        left = word24((int64_t)left - 1);
    } while (left != 0u);
}

CHIP_JOB(cx4_rotate_points, 0u) {
    Turn turns[3] = {turn_from_byte(c->r[1]), turn_from_byte(c->r[2]), turn_from_byte(c->r[3])};
    int32_t centre_depth = chip_signed(c->r[3]) >> 8;
    int32_t eye = chip_signed(c->r[4]);
    uint32_t left = c->r[0];
    uint32_t at = 0u;
    do {
        project_point(c, at, turns, centre_depth, eye);
        at += POINT_BYTES;
        left = word24((int64_t)left - 1);
    } while (left != 0u);
    build_lines(c);
}

CHIP_JOB(cx4_rotate_point, CHIP_R(0) | CHIP_R(1)) {
    Turn turns[3] = {turn_from_byte(c->r[3]), turn_from_byte(c->r[3] >> 8), turn_from_byte(c->r[3] >> 16)};
    int32_t scale = chip_signed(c->r[5]);
    Point point = {chip_signed(c->r[0]), chip_signed(c->r[1]), fit((int64_t)c->r[2] - c->r[4])};
    turn_point(&point, turns);
    c->r[0] = word24(scaled(point.x, scale, 24u));
    c->r[1] = word24(scaled(point.y, scale, 24u));
}
