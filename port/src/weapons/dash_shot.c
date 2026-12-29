#include "weapons/common.h"

static void dash_shot_remove(Game *g) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_DASH_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(dash_shot_start) {
    init_buster_shot(g);
    add_ram8(g, WRAM_PLAYER_DASH_SHOT_COUNT, 1);
    set_speed_by_facing(g, 0x0600u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_hitbox(g, SMALL_SHOT_START_DATA);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x08u);
    start_anim(g, 0x04u);
}

ROUTINE(dash_shot_fly) {
    move_brake_both(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        dash_shot_remove(g);
    } else {
        step_anim(g);
    }
}

ROUTINE(dash_shot_deflected) {
    negate_obj16(g, OBJ_X_SPEED);
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    draw_on_screen(g);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(dash_shot_hit) {
    add_obj8(g, OBJ_INVULNERABLE, 1);
    spawn_hit_spark(g);
    dash_shot_remove(g);
}

ROUTINE(update_dash_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: dash_shot_start(g); break;
    case 2u: dash_shot_fly(g); break;
    case 4u: dash_shot_deflected(g); break;
    case 6u:
    case 8u: dash_shot_hit(g); break;
    default: break;
    }
}
