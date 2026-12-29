#include "effects/common.h"

#define M7A_REGISTER 0x211Bu
#define M7B_REGISTER 0x211Cu
#define PRODUCT_LOW 0x2134u
#define PRODUCT_MIDDLE 0x2135u
#define PRODUCT_HIGH 0x2136u
#define DIVIDEND_REGISTER 0x4204u
#define DIVISOR_REGISTER 0x4206u
#define QUOTIENT_REGISTER 0x4214u
#define LOB_X_SPEED 0x00u
#define LOB_Y_SPEED 0x02u
#define LOB_X 0x00u
#define LOB_Y 0x02u
#define LOB_TARGET_X 0x04u
#define LOB_TARGET_Y 0x06u
#define LOB_POWER 0x08u
#define LOB_DISTANCE 0x0Au
#define LOB_HEIGHT 0x0Cu
#define LOB_HEIGHT_HIGH 0x0Eu
#define LOB_ANGLE 0x10u
#define LOB_LEFT 0x12u
#define LOB_ABOVE 0x13u
#define LOB_TIME 0x14u
#define LOB_FALL 0x16u
#define LOB_STEP 0x18u
#define LOB_MISSED 0x1Au

ROUTINE(face_player) {
    clear_obj_bits(g, OBJ_ATTR, 0x40u);
    uint8_t facing = ram16(g, WRAM_PLAYER_X) >= obj16(g, OBJ_X) ? 0x40u : 0u;
    set_a8(g, facing);
    set_obj_bits(g, OBJ_ATTR, facing);
}

ROUTINE(platform_push_player) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            if (ram16(g, 4u) >= 8u) {
                uint16_t index = 0u;
                uint16_t value_2 = 0u;
                if ((ram16(g, 2u) & 0x8000u) == 0u) {
                    if (ram16(g, 6u) < 6u) {
                        value_2 = ram16(g, 6u);
                        index = 8u;
                    } else {
                        value_2 = 0u;
                        index = 8u;
                    }
                } else {
                    set_obj16(g, OBJ_CONTACT, obj16(g, OBJ_CONTACT) | 1u);
                    uint16_t value = 0u;
                    if (ram16(g, 6u) < 6u) {
                        value = ram16(g, 6u);
                    } else {
                        value = 5u;
                    }
                    value_2 = 0u - (value - 1u);
                    index = 4u;
                }
                set_ram16(g, WRAM_PLAYER_Y, value_2 + ram16(g, WRAM_PLAYER_Y));
                set_ram16(g, WRAM_PLAYER_CONTACT, ram16(g, WRAM_PLAYER_CONTACT) | index);
            }
            set_ram8(g, 0x0Au, obj16(g, OBJ_Y) - near16(g, 0x09D8u + PLAYER_Y));
            set_ram8(g, 0x0Cu, near8(g, near16(g, 0x09D8u + PLAYER_HITBOX) + OBJ_STATE) + near8(g, near16(g, 0x09D8u + PLAYER_HITBOX) + OBJ_STEP));
            uint8_t value_7 = ((((0u - near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE)) + near8(g, obj16(g, OBJ_HITBOX) + OBJ_STEP)) + ram8(g, 0x0Cu)) + (((uint32_t)(uint8_t)(0u - near8(g, obj16(g, OBJ_HITBOX) + OBJ_STATE)) + near8(g, obj16(g, OBJ_HITBOX) + OBJ_STEP) > 0xFFu) ? 1u : 0u)) - ram8(g, 0x0Au);
            uint8_t value_3 = 0u;
            if ((value_7 & 0x80u) == 0u) {
                value_3 = value_7;
            } else {
                uint8_t value_6 = 0u - value_7;
                value_3 = value_6;
            }
            uint16_t index_5 = 0u;
            if (value_3 < 5u) {
                index_5 = obj16(g, OBJ_HITBOX);
            } else {
                uint16_t index_2 = 0u;
                if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
                    index_2 = 0x09D8u;
                } else {
                    index_2 = 2u;
                }
                uint16_t value_4 = 0u;
                if (ram16(g, 4u) < 6u) {
                    value_4 = ram16(g, 4u);
                } else {
                    value_4 = 5u;
                }
                uint16_t index_4 = 0u;
                uint16_t value_5 = 0u;
                if ((ram16(g, 0u) & 0x8000u) == 0u) {
                    value_5 = value_4 - 1u;
                    index_4 = index_2;
                } else {
                    uint16_t index_3 = 0u;
                    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
                        index_3 = index_2;
                    } else {
                        index_3 = 1u;
                    }
                    value_5 = 0u - (value_4 - 1u);
                    index_4 = index_3;
                }
                set_ram16(g, WRAM_PLAYER_X, value_5 + ram16(g, WRAM_PLAYER_X));
                set_ram16(g, WRAM_PLAYER_CONTACT, ram16(g, WRAM_PLAYER_CONTACT) | index_4);
                index_5 = ram16(g, 0u);
            }
            g->y = (uint8_t)index_5;
        }
    }
}

static void multiply(Game *g, uint8_t low, uint8_t high, uint8_t by) {
    reg_write8(g, M7A_REGISTER, low);
    reg_write8(g, M7A_REGISTER, high);
    reg_write8(g, M7B_REGISTER, 0u);
    reg_write8(g, M7B_REGISTER, by);
}

ROUTINE(set_lob_speeds) {
    uint16_t at = (uint16_t)((uint8_t)(obj8(g, LOB_ANGLE) + 1u) * 4u);
    uint32_t tables[2] = {SET_LOB_SPEEDS_DATA, SET_LOB_SPEEDS_DATA_3};
    uint32_t speeds[2] = {LOB_X_SPEED, LOB_Y_SPEED};
    for (int axis = 0; axis < 2; axis++) {
        uint8_t low = table8(g, tables[axis], at);
        uint8_t high = table8(g, axis == 0 ? SET_LOB_SPEEDS_DATA_2 : SET_LOB_SPEEDS_DATA_4, at);
        multiply(g, low, high, obj8(g, LOB_POWER));
        reg_read8(g, PRODUCT_LOW);
        set_obj8(g, speeds[axis], reg_read8(g, PRODUCT_MIDDLE));
        set_obj8(g, speeds[axis] + 1u, reg_read8(g, PRODUCT_HIGH));
    }
    g->x = at & 0xFFu;
}

ROUTINE(compare_lob_distance) {
    multiply(g, obj8(g, LOB_X_SPEED), obj8(g, LOB_X_SPEED + 1u), obj8(g, LOB_TIME));
    reg_read8(g, PRODUCT_LOW);
    g->c = reg_read16(g, PRODUCT_MIDDLE) >= obj16(g, LOB_DISTANCE);
}

ROUTINE(find_lob_time) {
    set_obj16(g, LOB_TIME, 0u);
    set_obj16(g, LOB_MISSED, 0u);
    set_obj16(g, LOB_FALL, obj16(g, LOB_Y_SPEED));
    uint16_t height = 0u;
    for (;;) {
        uint32_t next = (uint32_t)height + obj16(g, LOB_FALL);
        if (next > 0xFFFFu || next >= obj16(g, LOB_HEIGHT_HIGH)) {
            break;
        }
        height = (uint16_t)next;
        set_obj16(g, LOB_TIME, (uint16_t)(obj16(g, LOB_TIME) + 1u));
        if (obj8(g, LOB_ABOVE) != 0u) {
            uint16_t faster = (uint16_t)(obj16(g, LOB_FALL) + 0x40u);
            if (faster >= 0x2000u) {
                break;
            }
            set_obj16(g, LOB_FALL, faster);
        } else {
            if (obj16(g, LOB_FALL) < 0x40u) {
                set_obj16(g, LOB_MISSED, (uint16_t)(obj16(g, LOB_MISSED) + 1u));
                break;
            }
            set_obj16(g, LOB_FALL, (uint16_t)(obj16(g, LOB_FALL) - 0x40u));
        }
    }
    reg_write16(g, DIVIDEND_REGISTER, obj16(g, LOB_Y_SPEED));
    reg_write8(g, DIVISOR_REGISTER, 0x40u);
    uint16_t rise = (uint16_t)(reg_read16(g, QUOTIENT_REGISTER) << 1);
    g->x = obj8(g, LOB_ABOVE);
    if (g->x != 0u) {
        set_obj16(g, LOB_TIME, (uint16_t)(rise + obj16(g, LOB_TIME)));
    } else {
        set_obj16(g, LOB_TIME, (uint16_t)(rise - obj16(g, LOB_TIME)));
    }
}

static bool aim_again(Game *g) {
    set_lob_speeds(g);
    find_lob_time(g);
    if (obj8(g, LOB_MISSED) != 0u) {
        return true;
    }
    compare_lob_distance(g);
    return g->c;
}

ROUTINE(aim_lob) {
    uint16_t page = g->dp;
    g->dp = 0u;
    set_obj16(g, LOB_LEFT, 0u);
    set_obj16(g, LOB_ANGLE, 0xFFFFu);
    uint16_t distance = (uint16_t)(obj16(g, LOB_X) - obj16(g, LOB_TARGET_X));
    if (distance & 0x8000u) {
        set_obj16(g, LOB_LEFT, (uint16_t)(obj16(g, LOB_LEFT) + 1u));
        distance = (uint16_t)(0u - distance);
    }
    set_obj16(g, LOB_DISTANCE, distance);
    uint16_t height = (uint16_t)(obj16(g, LOB_TARGET_Y) - obj16(g, LOB_Y));
    if (!((uint16_t)(height - 0x100u) & 0x8000u)) {
        height = 0x00FFu;
    }
    if (height & 0x8000u) {
        set_obj16(g, LOB_ABOVE, (uint16_t)(obj16(g, LOB_ABOVE) + 1u));
        height = (uint16_t)(0u - height);
    }
    set_obj16(g, LOB_HEIGHT, height);
    set_obj16(g, LOB_HEIGHT_HIGH, (uint16_t)((height << 8) | (height >> 8)));
    set_obj16(g, LOB_POWER, (uint16_t)(obj16(g, LOB_POWER) >> 5));
    if (aim_again(g)) {
        set_obj8(g, LOB_STEP, 0x10u);
        set_obj8(g, LOB_ANGLE, 0x20u);
        do {
            set_lob_speeds(g);
            find_lob_time(g);
            bool raise_angle = obj8(g, LOB_MISSED) != 0u;
            if (!raise_angle) {
                compare_lob_distance(g);
                raise_angle = g->c;
            }
            int step = obj8(g, LOB_STEP);
            add_obj8(g, LOB_ANGLE, raise_angle ? step : -step);
            set_obj8(g, LOB_STEP, (uint8_t)(obj8(g, LOB_STEP) >> 1));
        } while (obj8(g, LOB_STEP) != 0u);
        set_lob_speeds(g);
    }
    if (obj8(g, LOB_LEFT) != 0u) {
        set_obj16(g, LOB_X_SPEED, (uint16_t)(0u - obj16(g, LOB_X_SPEED)));
    }
    g->dp = page;
}
