#include "effects/common.h"

#define ORB_TURN_TIME OBJ_SPAWN_FLAG
#define ORB_LIFE (OBJ_SPAWN_FLAG + 1u)

static void start_with_life(Game *g, uint8_t life) {
    set_obj8(g, ORB_LIFE, life);
    g->x = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_PARAM, table8(g, DEATH_ORB_SHORT_LIFE_DATA, g->x));
    g->x = (uint8_t)(obj8(g, OBJ_PARAM) * 4u);
    set_obj16(g, OBJ_X_SPEED, (uint16_t)(table16(g, DIRECTION_X_SPEEDS, g->x) * 2u));
    set_obj16(g, OBJ_Y_SPEED, table16(g, DIRECTION_Y_SPEEDS, g->x));
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_ATTR, 0x32u);
    set_obj8(g, OBJ_SPRITE_SET, 0x1Du);
    start_anim(g, 0u);
}

ROUTINE(death_orb_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, ORB_TURN_TIME, 1u);
    start_with_life(g, 0x40u);
}

ROUTINE(death_orb_short_life) {
    start_with_life(g, 0x20u);
}

ROUTINE(death_orb_spiral) {
    move_object(g);
    step_anim(g);
    uint8_t time = (uint8_t)(obj8(g, OBJ_STEP) + 1u);
    set_obj8(g, OBJ_STEP, time);
    if (time >= obj8(g, ORB_TURN_TIME)) {
        add_obj8(g, ORB_TURN_TIME, 1);
        set_obj8(g, OBJ_STEP, 0u);
        add_obj8(g, OBJ_PARAM, 2);
        g->x = (uint8_t)((obj8(g, OBJ_PARAM) & 0x1Fu) * 4u);
        set_obj16(g, OBJ_X_SPEED, (uint16_t)(table16(g, DIRECTION_X_SPEEDS, g->x) * 2u));
        set_obj16(g, OBJ_Y_SPEED, (uint16_t)(table16(g, DIRECTION_Y_SPEEDS, g->x) * 2u));
    }
    step_anim(g);
    add_obj8(g, ORB_LIFE, -1);
    if (obj8(g, ORB_LIFE) == 0u) {
        remove_object(g);
    }
}

ROUTINE(update_death_orb) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: death_orb_start(g); break;
    case 2u: death_orb_spiral(g); break;
    default: break;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_object(g);
    }
}
