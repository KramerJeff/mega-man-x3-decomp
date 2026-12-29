#include "player/common.h"

ROUTINE(set_state_speed) {
    set_ram8(g, 0u, obj8(g, PLAYER_SUB_STATE));
    g->x = (uint8_t)((obj8(g, PLAYER_SUB_STATE) << 1) + ram8(g, 0u));
    set_speed_from_table(g);
}

ROUTINE(set_speed_from_table) {
    uint16_t value = 0u;
    if ((obj16(g, PLAYER_FACING_WORD) & 0x4000u) != 0u) {
        value = rom16(g, SET_SPEED_FROM_TABLE_DATA + g->x);
    } else {
        value = 0u - rom16(g, SET_SPEED_FROM_TABLE_DATA + g->x);
    }
    set_obj16(g, PLAYER_X_SPEED, value);
    set_obj16(g, PLAYER_Y_SPEED, rom16(g, SET_SPEED_FROM_TABLE_Y_SPEED + g->x));
    set_obj8(g, PLAYER_Y_ACCEL, rom8(g, SET_SPEED_FROM_TABLE_Y_ACCEL + g->x));
    g->a = (rom8(g, SET_SPEED_FROM_TABLE_Y_ACCEL - 1u + g->x) << 8) | rom8(g, SET_SPEED_FROM_TABLE_Y_ACCEL + g->x);
}

ROUTINE(set_slope_speed) {
    slope_to_facing_frame(g);
    g->x = (uint8_t)(g->a << 1);
    set_obj16(g, PLAYER_X_SPEED, toward_facing(g, rom16(g, SET_SLOPE_SPEED_DATA + g->x)));
}

ROUTINE(set_air_speed) {
    uint16_t slot = g->x;
    uint16_t second = g->y;
    uint16_t result = g->a;
    read_facing(g);
    uint16_t value_2 = 0u;
    if (g->z) {
        value_2 = (high_byte(result) << 8) | (uint8_t)g->a;
    } else {
        uint16_t value = 0u;
        if ((obj16(g, PLAYER_FACING_WORD) & 0x4000u) != 0u) {
            value = obj16(g, PLAYER_RUN_SPEED);
        } else {
            value = 0u - obj16(g, PLAYER_RUN_SPEED);
        }
        set_obj16(g, PLAYER_X_SPEED, value);
        value_2 = value;
    }
    g->a = value_2;
    g->x = (uint8_t)slot;
    g->y = (uint8_t)second;
}
