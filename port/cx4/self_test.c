#include "common.h"

#define SUMMED_BYTES 0x800u

static const uint32_t fixed_numbers[16] = {
    0x000000u, 0xFFFFFFu, 0x00FF00u, 0xFF0000u, 0x00FFFFu, 0xFFFF00u, 0x800000u, 0x7FFFFFu,
    0x008000u, 0x007FFFu, 0xFF7FFFu, 0xFFFF7Fu, 0x010000u, 0xFEFFFFu, 0x000100u, 0x00FEFFu,
};

CHIP_JOB(cx4_test_return_0, CHIP_R(0)) {
    c->r[0] = 0u;
}

CHIP_JOB(cx4_test_return_1, CHIP_R(0)) {
    c->r[0] = 1u;
}

CHIP_JOB(cx4_test_return_2, CHIP_R(0)) {
    c->r[0] = 2u;
}

CHIP_JOB(cx4_test_return_3, CHIP_R(0)) {
    c->r[0] = 3u;
}

CHIP_JOB(cx4_test_return_4, CHIP_R(0)) {
    c->r[0] = 4u;
}

CHIP_JOB(cx4_test_return_5, CHIP_R(0)) {
    c->r[0] = 5u;
}

CHIP_JOB(cx4_test_return_6, CHIP_R(0)) {
    c->r[0] = 6u;
}

CHIP_JOB(cx4_test_return_7, CHIP_R(0)) {
    c->r[0] = 7u;
}

CHIP_JOB(cx4_test_return_8, CHIP_R(0)) {
    c->r[0] = 8u;
}

CHIP_JOB(cx4_test_return_9, CHIP_R(0)) {
    c->r[0] = 9u;
}

CHIP_JOB(cx4_test_return_10, CHIP_R(0)) {
    c->r[0] = 10u;
}

CHIP_JOB(cx4_test_return_11, CHIP_R(0)) {
    c->r[0] = 11u;
}

CHIP_JOB(cx4_test_return_12, CHIP_R(0)) {
    c->r[0] = 12u;
}

CHIP_JOB(cx4_test_return_13, CHIP_R(0)) {
    c->r[0] = 13u;
}

CHIP_JOB(cx4_test_return_14, CHIP_R(0)) {
    c->r[0] = 14u;
}

CHIP_JOB(cx4_test_return_15, CHIP_R(0)) {
    c->r[0] = 15u;
}

CHIP_JOB(cx4_test_sum_ram, CHIP_R(0)) {
    uint32_t sum = 0u;
    for (uint32_t at = 0u; at < SUMMED_BYTES; at++) {
        sum += ram8(c, at);
    }
    c->r[0] = sum;
}

CHIP_JOB(cx4_test_square, CHIP_R(1) | CHIP_R(2)) {
    int64_t square = (int64_t)chip_signed(c->r[0]) * chip_signed(c->r[0]);
    c->r[1] = word24(square);
    c->r[2] = word24(square >> 24);
}

CHIP_JOB(cx4_test_constants, 0u) {
    for (uint32_t i = 0u; i < 16u; i++) {
        set_ram24(c, i * 3u, fixed_numbers[i]);
    }
}

CHIP_JOB(cx4_test_sum_table, CHIP_R(0)) {
    uint32_t sum = 0u;
    for (uint32_t i = 0u; i < TABLE_WORDS; i++) {
        uint32_t word = table_at(i);
        sum += (word & 0xFFu) + ((word >> 8) & 0xFFu) + (word >> 16);
    }
    c->r[0] = word24(sum);
}
