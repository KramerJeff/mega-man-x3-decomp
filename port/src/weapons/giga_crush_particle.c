#include "weapons/common.h"

#define OBJ_WAIT OBJ_GROUP
#define RAY 0x80u

static uint16_t signed_byte(const Game *g, uint32_t address) {
    return (uint16_t)(int16_t)(int8_t)rom8(g, address);
}

ROUTINE(giga_crush_spark_place) {
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj16(g, OBJ_X, (uint16_t)(signed_byte(g, GIGA_CRUSH_SPARK_PLACE_DATA + g->x) + ram16(g, WRAM_PLAYER_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(signed_byte(g, GIGA_CRUSH_SPARK_PLACE_DATA_2 + g->x) + ram16(g, WRAM_PLAYER_Y)));
}

ROUTINE(giga_crush_spark_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_ATTR, rom8(g, GIGA_CRUSH_SPARK_START_DATA + g->x) | 0x36u);
    giga_crush_spark_place(g);
    set_obj8(g, OBJ_WAIT, 0x34u);
    set_obj8(g, OBJ_SPRITE_SET, 0x83u);
    start_anim(g, 0x00u);
}

ROUTINE(giga_crush_spark_wait) {
    add_obj8(g, OBJ_WAIT, -1);
    if (obj8(g, OBJ_WAIT) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    step_anim(g);
}

ROUTINE(giga_crush_spark_grow) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 0x01u);
    }
    step_anim(g);
}

ROUTINE(giga_crush_spark_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    step_anim(g);
}

ROUTINE(giga_crush_spark_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: giga_crush_spark_wait(g); break;
    case 2u: giga_crush_spark_grow(g); break;
    case 4u: giga_crush_spark_end(g); break;
    default: break;
    }
    giga_crush_spark_place(g);
    if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_near_screen(g);
    }
}

ROUTINE(giga_crush_particle_remove) {
    remove_object(g);
}

ROUTINE(giga_crush_ray_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, 0x36u);
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, GIGA_CRUSH_RAY_START_DATA + g->x));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0x0020u);
    set_obj16(g, OBJ_X, (uint16_t)(random8(g) + ram16(g, WRAM_CAMERA_X)));
    set_obj16(g, OBJ_Y, (uint16_t)(random8(g) + ram16(g, WRAM_CAMERA_Y)));
    set_obj8(g, OBJ_SPRITE_SET, 0x83u);
    start_anim(g, (uint8_t)((obj8(g, OBJ_PARAM) & 0x7Fu) + 2u));
    draw_on_screen(g);
}

ROUTINE(giga_crush_ray_rise) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_speed_y_brake_x(g);
    draw_on_screen(g);
}

ROUTINE(update_giga_crush_particle) {
    bool ray = obj8(g, OBJ_PARAM) >= RAY;
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u:
        if (ray) {
            giga_crush_ray_start(g);
        } else {
            giga_crush_spark_start(g);
        }
        break;
    case 2u:
        if (ray) {
            giga_crush_ray_rise(g);
        } else {
            giga_crush_spark_run(g);
        }
        break;
    case 4u: giga_crush_particle_remove(g); break;
    default: break;
    }
}
