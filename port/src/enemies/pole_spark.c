#include "helpers.h"

ROUTINE(update_pole_spark) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: pole_spark_start(g); break;
    case 2u: pole_spark_run(g); break;
    case 4u: pole_spark_remove(g); break;
    default: break;
    }
}

ROUTINE(pole_spark_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, 0x36u, obj16(g, OBJ_Y) - 0x0028u);
    set_obj16(g, 0x38u, obj16(g, OBJ_Y) + 0x0028u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)POLE_SPARK_START_DATA);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    g->a = (high_byte((uint16_t)POLE_SPARK_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(pole_spark_run) {
    draw_on_screen(g);
    pole_spark_check_player_near(g);
    if (g->z) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: pole_spark_pick_direction(g); break;
    case 2u: pole_spark_slide(g); break;
    default: break;
    }
    hurt_player_on_touch(g);
    step_anim(g);
}

ROUTINE(pole_spark_pick_direction) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    direction_to_player(g);
    if ((int8_t)((uint8_t)g->a - 0x18u) < 0 && (int8_t)((uint8_t)g->a - 8u) >= 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFEE0u);
        return;
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0120u);
}

ROUTINE(pole_spark_slide) {
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x36u)) & 0x8000u) != 0u || ((uint16_t)(obj16(g, OBJ_Y) - obj16(g, 0x38u)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
    }
    move_object_y(g);
}

ROUTINE(pole_spark_check_player_near) {
    uint16_t value = 0u;
    if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
        value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
    } else {
        value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
    }
    if ((int16_t)(value - 0x0150u) >= 0) {
        uint16_t value_2 = 0u;
        if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y);
        } else {
            value_2 = ((obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) ^ 0x0FFFu) + 1u;
        }
        if ((int16_t)(value_2 - 0x0150u) >= 0) {
            g->z = true;
            return;
        }
    }
    g->z = false;
}

ROUTINE(pole_spark_remove) {
    remove_and_respawn(g);
}
