#include "weapons/common.h"

static void small_shot_remove(Game *g) {
    drop_shot(g);
}

ROUTINE(small_shot_start) {
    init_buster_shot(g);
    set_speed_by_facing(g, 0x0400u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, SMALL_SHOT_START_DATA);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0x40u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x08u);
    start_anim(g, 0x04u);
}

ROUTINE(small_shot_fly) {
    if (!faces_right(g)) {
        move_brake_both(g);
        if ((int16_t)(0xFA00u - obj16(g, OBJ_X_SPEED)) >= 0) {
            set_obj16(g, OBJ_X_SPEED, 0xFA00u);
        }
    } else {
        move_brake_y_speed_x(g);
        if ((int16_t)(0x0600u - obj16(g, OBJ_X_SPEED)) < 0) {
            set_obj16(g, OBJ_X_SPEED, 0x0600u);
        }
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        small_shot_remove(g);
    } else {
        step_anim(g);
    }
}

ROUTINE(small_shot_deflected) {
    negate_obj16(g, OBJ_X_SPEED);
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    draw_on_screen(g);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(small_shot_hit) {
    add_obj8(g, OBJ_INVULNERABLE, 1);
    spawn_hit_spark(g);
    small_shot_remove(g);
}

ROUTINE(update_small_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: small_shot_start(g); break;
    case 2u: small_shot_fly(g); break;
    case 4u: small_shot_deflected(g); break;
    case 6u:
    case 8u: small_shot_hit(g); break;
    default: break;
    }
}
