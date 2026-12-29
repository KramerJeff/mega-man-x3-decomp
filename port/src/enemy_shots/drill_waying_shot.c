#include "helpers.h"

ROUTINE(update_drill_waying_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: drill_waying_shot_start(g); break;
    case 2u: drill_waying_shot_run(g); break;
    case 4u: drill_waying_shot_remove(g); break;
    case 6u: drill_waying_shot_ignore_catch(g); break;
    case 8u: drill_waying_shot_resume(g); break;
    case 0x0Au: drill_waying_shot_ignore_stun(g); break;
    default: break;
    }
}

ROUTINE(drill_waying_shot_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, 0x3Bu, 0u);
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: drill_waying_drill_start(g); break;
    case 2u: drill_waying_bomb_start(g); break;
    default: break;
    }
}

ROUTINE(drill_waying_drill_start) {
    set_obj8(g, OBJ_DAMAGE, 2u);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        value = 0x0050u;
    } else {
        value = 0xFFB0u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRILL_WAYING_DRILL_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, 0x35u, 0x10u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    g->a = (high_byte((uint16_t)DRILL_WAYING_DRILL_START_DATA) << 8) | 1u;
    set_anim(g);
}

ROUTINE(drill_waying_bomb_start) {
    set_obj8(g, OBJ_DAMAGE, 1u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj16(g, OBJ_Y_SPEED, 0x0500u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)DRILL_WAYING_BOMB_START_DATA);
    set_obj8(g, OBJ_Y_ACCEL, 0x40u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    g->a = (high_byte((uint16_t)DRILL_WAYING_BOMB_START_DATA) << 8) | 3u;
    set_anim(g);
}

ROUTINE(drill_waying_shot_ignore_catch) {
    set_obj8(g, OBJ_STATE, 2u);
    drill_waying_shot_run(g);
}

ROUTINE(drill_waying_shot_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    drill_waying_shot_run(g);
}

ROUTINE(drill_waying_shot_ignore_stun) {
    set_obj8(g, OBJ_STATE, 2u);
    drill_waying_shot_run(g);
}

ROUTINE(drill_waying_shot_unused_return) {
    (void)g;
}

ROUTINE(drill_waying_shot_run) {
    move_brake_both_signed(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: drill_waying_drill_push_out(g); break;
    case 2u: drill_waying_drill_fly(g); break;
    case 4u: drill_waying_drill_bore_wall(g); break;
    case 6u: drill_waying_bomb_fall(g); break;
    default: break;
    }
    take_shot_hits(g);
    step_anim(g);
}

ROUTINE(drill_waying_drill_push_out) {
    hurt_player_on_touch(g);
    add_obj8(g, 0x35u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        start_anim(g, 2u);
        set_obj8(g, OBJ_SUB_STATE, 2u);
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            value = 0x0200u;
        } else {
            value = 0xFE00u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(drill_waying_drill_fly) {
    hurt_player_on_touch(g);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        return;
    }
    drill_waying_drill_spawn_wall_dust(g);
    set_obj8(g, 0x35u, 0x30u);
    uint16_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
        value = 0x0050u;
    } else {
        value = 0xFFB0u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(drill_waying_drill_bore_wall) {
    hurt_player_on_touch(g);
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, 0x3Bu, 2u);
        return;
    }
    play_sound_centred(g, 0x45u);
    if ((obj8(g, 0x35u) & 7u) == 0u) {
        drill_waying_drill_spawn_debris(g);
    }
}

ROUTINE(drill_waying_bomb_fall) {
    collide_terrain(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Fu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        hurt_player_on_touch(g);
        if (g->z) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    index_2 = index;
    g->y = index_2;
}

ROUTINE(drill_waying_shot_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        spawn_explosion(g);
    }
    remove_enemy(g);
}

ROUTINE(drill_waying_drill_spawn_debris) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x20u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 6u);
        set_near8(g, g->x + OBJ_ANIM_FLAGS, 8u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t value = 0u;
        if ((near8(g, g->x + OBJ_ATTR) & 0x40u) != 0u) {
            value = 0xFE80u;
        } else {
            value = 0x0180u;
        }
        set_near16(g, g->x + OBJ_X_SPEED, value);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(drill_waying_drill_spawn_wall_dust) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index_2 = 0u;
    if (!g->z) {
        index_2 = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x16u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_LAYER, 4u);
        set_near8(g, g->x + OBJ_PARAM, 0x0Fu);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        uint16_t index = 0u;
        if ((near8(g, g->x + OBJ_ATTR) & 0x40u) != 0u) {
            index = 0x0016u;
        } else {
            index = 0xFFEAu;
        }
        set_near16(g, g->x + OBJ_X, index + obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
        index_2 = index;
    }
    g->y = (uint8_t)index_2;
}
