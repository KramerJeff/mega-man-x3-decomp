#include "helpers.h"

ROUTINE(update_byte_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: byte_shot_start(g); break;
    case 2u: byte_shot_run(g); break;
    case 4u: byte_shot_remove(g); break;
    case 6u: byte_shot_caught(g); break;
    case 8u: byte_shot_resume(g); break;
    case 0x0Au: byte_shot_stunned(g); break;
    default: break;
    }
}

ROUTINE(byte_shot_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            byte_shot_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(byte_shot_resume) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    byte_shot_run(g);
}

ROUTINE(byte_shot_stunned) {
    run_enemy_stun(g);
}

ROUTINE(byte_shot_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: byte_mine_start(g); break;
    case 2u: byte_uppercut_throw_start(g); break;
    case 4u: byte_punch_throw_start(g); break;
    default: break;
    }
}

ROUTINE(byte_mine_start) {
    set_obj8(g, OBJ_STATE, 2u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFCu;
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_HITBOX, 0x4Bu);
    set_obj8(g, OBJ_HITBOX + 1u, 0xEEu);
    start_anim(g, 0x0Bu);
}

ROUTINE(byte_uppercut_throw_start) {
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0x0800u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BYTE_UPPERCUT_THROW_START_DATA);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    set_obj8(g, OBJ_Y_ACCEL, 0x10u);
}

ROUTINE(byte_punch_throw_start) {
    if (ram8(g, WRAM_PLAYER_HEALTH) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 2u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFAu;
    } else {
        value = 6u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)BYTE_UPPERCUT_THROW_START_DATA);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
}

ROUTINE(byte_shot_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: byte_mine_run(g); break;
    case 2u: byte_uppercut_throw_run(g); break;
    case 4u: byte_punch_throw_run(g); break;
    default: break;
    }
}

ROUTINE(byte_mine_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: byte_mine_fly(g); break;
        case 2u: byte_mine_stick_and_pull(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
}

ROUTINE(byte_mine_fly) {
    move_object_x(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, 0x3Au, 0xE0u);
        set_obj8(g, 0x3Bu, 1u);
        start_anim(g, 0x0Cu);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
    step_anim(g);
}

ROUTINE(byte_mine_stick_and_pull) {
    add_obj16(g, 0x3Au, -1);
    if (obj16(g, 0x3Au) == 0u || (ram8(g, WRAM_SCENE_VARS + 2u) == 4u && ram8(g, WRAM_SCENE_VARS + 3u) == 4u)) {
        set_obj8(g, OBJ_STATE, 4u);
        spawn_explosion(g);
        return;
    }
    if ((ram8(g, WRAM_PLAYER_TERRAIN_TOUCH) & 3u) == 0u) {
        byte_mine_pull_player(g);
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(byte_uppercut_throw_run) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        set_ram8(g, WRAM_PLAYER_Y, obj8(g, OBJ_Y));
        set_ram8(g, WRAM_PLAYER_Y + 1u, obj8(g, OBJ_Y + 1u));
        add_obj8(g, 0x3Au, -1);
        if (obj8(g, 0x3Au) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
        return;
    }
    add_obj8(g, OBJ_LAST_X, -1);
    add_obj8(g, OBJ_LAST_Y, -1);
    move_brake_both(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Bu) == 0u) {
        set_ram8(g, WRAM_PLAYER_Y, obj8(g, OBJ_Y));
        set_ram8(g, WRAM_PLAYER_Y + 1u, obj8(g, OBJ_Y + 1u));
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x3Au, 0x14u);
    damage_player(g);
}

ROUTINE(byte_punch_throw_run) {
    add_obj8(g, OBJ_LAST_X, -1);
    move_object_x(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
        set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    damage_player(g);
}

ROUTINE(byte_shot_remove) {
    remove_enemy(g);
}

ROUTINE(byte_mine_pull_player) {
    uint8_t value = 0u;
    if ((obj8(g, OBJ_X) & 0x80u) == 0u) {
        set_ram8(g, 0u, 1u);
        value = ram8(g, WRAM_PLAYER_X) - 0x10u;
    } else {
        set_ram8(g, 0u, 0xFFu);
        value = 0xF0u - ram8(g, WRAM_PLAYER_X);
    }
    if (value < 0x48u) {
        if (value >= 0x32u) {
            if ((ram8(g, WRAM_FRAME_COUNTER) & 3u) != 0u) {
                return;
            }
        } else if (value >= 0x1Eu && (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
            return;
        }
        set_ram8(g, WRAM_PLAYER_X, ram8(g, 0u) + ram8(g, WRAM_PLAYER_X));
    }
}
