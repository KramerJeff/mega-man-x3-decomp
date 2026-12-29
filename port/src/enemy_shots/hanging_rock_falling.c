#include "helpers.h"

ROUTINE(update_hanging_rock_falling) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: hanging_rock_falling_start(g); break;
    case 2u: hanging_rock_falling_run(g); break;
    case 4u: hanging_rock_falling_remove(g); break;
    case 6u: hanging_rock_falling_ignore_catch(g); break;
    case 8u: hanging_rock_falling_resume(g); break;
    case 0x0Au: hanging_rock_falling_ignore_stun(g); break;
    default: break;
    }
}

ROUTINE(hanging_rock_falling_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HANGING_ROCK_FALLING_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    g->a = (high_byte((uint16_t)HANGING_ROCK_FALLING_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(hanging_rock_falling_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    hanging_rock_falling_run(g);
}

ROUTINE(hanging_rock_falling_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    hanging_rock_falling_run(g);
}

ROUTINE(hanging_rock_falling_ignore_stun) {
    set_obj8(g, OBJ_STATE, 2u);
    hanging_rock_falling_run(g);
}

ROUTINE(hanging_rock_falling_run) {
    move_brake_both_signed(g);
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: hanging_rock_falling_fall(g); break;
    case 2u: hanging_rock_falling_break(g); break;
    default: break;
    }
}

ROUTINE(hanging_rock_falling_remove) {
    remove_enemy(g);
}

ROUTINE(hanging_rock_falling_fall) {
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(hanging_rock_falling_break) {
    hanging_rock_falling_change_blocks(g);
    set_ram8(g, 0u, 2u);
    set_ram8(g, 1u, 0x2Du);
    set_a8(g, 8u);
    spawn_debris_piece(g);
    set_a8(g, 9u);
    spawn_debris_piece(g);
    set_a8(g, 0x0Au);
    spawn_debris_piece(g);
    set_a8(g, 0x0Bu);
    spawn_debris_piece(g);
    set_a8(g, 8u);
    spawn_debris_piece(g);
    set_a8(g, 9u);
    spawn_debris_piece(g);
    set_a8(g, 0x0Au);
    spawn_debris_piece(g);
    set_a8(g, 0x0Bu);
    spawn_debris_piece(g);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(hanging_rock_falling_change_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0020u);
    set_a8(g, obj8(g, OBJ_PARAM) + 4u);
    change_blocks_at(g);
}
