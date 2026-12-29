#include "helpers.h"

ROUTINE(update_tiger_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: tiger_shot_start(g); break;
    case 2u: tiger_shot_run(g); break;
    case 4u: tiger_shot_remove(g); break;
    case 6u: tiger_shot_caught(g); break;
    case 8u: tiger_shot_resume(g); break;
    case 0x0Au: tiger_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(tiger_shot_start) {
    switch (obj8(g, 0x3Cu)) {
    case 0u: tiger_ray_start(g); break;
    case 2u: tiger_slash_start(g); break;
    default: break;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(tiger_ray_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((obj8(g, OBJ_PARAM) & 0x3Eu) << 1)) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((obj8(g, OBJ_PARAM) & 0x3Eu) << 1)) << 1);
    set_obj16(g, OBJ_HITBOX, (uint16_t)TIGER_RAY_START_DATA);
    g->a = (high_byte((uint16_t)TIGER_RAY_START_DATA) << 8) | 1u;
    set_anim(g);
}

ROUTINE(tiger_slash_start) {
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj16(g, OBJ_HITBOX, rom16(g, TIGER_SLASH_START_DATA + (uint8_t)(obj8(g, OBJ_PARAM) << 1)));
}

ROUTINE(tiger_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            tiger_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(tiger_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    tiger_shot_run(g);
}

ROUTINE(tiger_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(tiger_shot_run) {
    switch (obj8(g, 0x3Cu)) {
    case 0u: tiger_ray_run(g); break;
    case 2u: tiger_slash_run(g); break;
    default: break;
    }
}

ROUTINE(tiger_ray_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        move_object(g);
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) != 0u) {
            hurt_player_on_touch(g);
            step_anim(g);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(tiger_slash_run) {
    set_obj8(g, OBJ_X, near8(g, obj16(g, 0x38u) + OBJ_X));
    set_obj8(g, OBJ_Y, near8(g, obj16(g, 0x38u) + OBJ_Y));
    set_obj8(g, 0x3Au, near8(g, obj16(g, 0x38u) + OBJ_FRAME_FLAGS));
    if ((obj8(g, 0x3Au) & 0x40u) == 0u) {
        if (obj8(g, 0x3Bu) != 0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
        g->y = (uint8_t)g->y;
        return;
    }
    set_obj8(g, 0x3Bu, 1u);
    set_obj8(g, OBJ_VISIBLE, 0x81u);
    g->y = (uint8_t)g->y;
    hurt_player_on_touch(g);
    set_obj8(g, OBJ_VISIBLE, 0u);
}

ROUTINE(tiger_shot_remove) {
    remove_enemy(g);
}
