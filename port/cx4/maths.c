#include "common.h"

#define ROOT_FRACTION_BITS 12u
#define SIXTEEN (16u << ROOT_FRACTION_BITS)

static uint32_t square_root(uint32_t value) {
    uint32_t left = 0u;
    uint32_t root = 0u;
    for (uint32_t digit = 0u; digit < 24u; digit++) {
        uint32_t trial = word24(root * 4u + 1u);
        left = word24((left << 2) | (value >> 22));
        value = word24(value << 2);
        root <<= 1;
        if (left >= trial) {
            left -= trial;
            root++;
        }
    }
    return root;
}

static uint32_t size_of(int32_t value) {
    return (uint32_t)(value < 0 ? -value : value);
}

static int32_t divide(int32_t value, int32_t by) {
    uint32_t quotient = by == 0 ? CHIP_MASK : size_of(value) / size_of(by);
    return (value < 0) != (by < 0) ? fit(-(int64_t)quotient) : fit(quotient);
}

static int32_t sine(uint32_t angle) {
    uint32_t half = angle & 0xFFu;
    uint32_t part = half < 0x80u ? half : 0xFFu - half;
    int32_t height = (int32_t)(table_at(TABLE_SINE + part) >> 1);
    return (angle & 0x100u) ? -height : height;
}

static int32_t cosine(uint32_t angle) {
    return sine(angle + 0x80u);
}

static int32_t signed16(uint32_t value) {
    return (int16_t)(uint16_t)value;
}

static uint32_t distance(int32_t x, int32_t y) {
    return square_root(word24((int64_t)x * x + (int64_t)y * y));
}

CHIP_JOB(cx4_sqrt, CHIP_R(0)) {
    c->r[0] = square_root(c->r[0]);
}

CHIP_JOB(cx4_sqrt_small, CHIP_R(0)) {
    c->r[0] = table_at(TABLE_ROOT + c->r[0]) >> 4;
}

CHIP_JOB(cx4_divide, CHIP_R(0)) {
    c->r[0] = word24(divide(chip_signed(c->r[0]), chip_signed(c->r[1])));
}

CHIP_JOB(cx4_sine, CHIP_R(0)) {
    c->r[0] = word24(sine(c->r[0]));
}

CHIP_JOB(cx4_cosine, CHIP_R(0)) {
    c->r[0] = word24(cosine(c->r[0]));
}

CHIP_JOB(cx4_set_length, CHIP_R(3) | CHIP_R(4)) {
    int32_t x = signed16(c->r[0]);
    int32_t y = signed16(c->r[1]);
    int32_t length = chip_signed(c->r[2]);
    int32_t sixteenth_x = scaled(x, length, 4u);
    int32_t sixteenth_y = scaled(y, length, 4u);
    uint32_t old_length = distance(x, y);
    if (old_length == SIXTEEN) {
        c->r[3] = word24(sixteenth_x);
        c->r[4] = word24(sixteenth_y);
    } else {
        int32_t whole_length = chip_signed(old_length) >> ROOT_FRACTION_BITS;
        c->r[3] = word24(divide(scaled(sixteenth_x, 16, 0u), whole_length));
        c->r[4] = word24(divide(scaled(sixteenth_y, 16, 0u), whole_length));
    }
}

static void polar(Chip *c, int32_t radius, uint32_t dropped_bits) {
    uint32_t angle = c->r[0];
    c->r[2] = word24(scaled(cosine(angle) >> 7, radius, dropped_bits));
    c->r[3] = word24(scaled(sine(angle) >> 7, radius, dropped_bits));
}

CHIP_JOB(cx4_polar, CHIP_R(2) | CHIP_R(3)) {
    polar(c, signed16(c->r[1]), 16u);
}

CHIP_JOB(cx4_polar_fine, CHIP_R(2) | CHIP_R(3)) {
    polar(c, chip_signed(c->r[1]), 8u);
}

CHIP_JOB(cx4_distance, CHIP_R(0)) {
    c->r[0] = distance(signed16(c->r[0]), signed16(c->r[1])) >> ROOT_FRACTION_BITS;
}

CHIP_JOB(cx4_angle, CHIP_R(2)) {
    int32_t x = signed16(c->r[0]);
    int32_t y = signed16(c->r[1]);
    int32_t length = (int32_t)(distance(x, y) >> ROOT_FRACTION_BITS);
    int32_t height = divide((int32_t)(size_of(y) << 7) - 1, length);
    uint32_t slant = table_at((uint32_t)(TABLE_ARCSINE + height)) >> 16;
    if (y < 0) {
        c->r[2] = x < 0 ? 0x100u + slant : 0x200u - slant;
    } else {
        c->r[2] = x < 0 ? 0x100u - slant : slant;
    }
}

CHIP_JOB(cx4_multiply, CHIP_R(0) | CHIP_R(1)) {
    int64_t product = (int64_t)chip_signed(c->r[0]) * chip_signed(c->r[1]);
    c->r[0] = word24(product);
    c->r[1] = word24(product >> 24);
}
