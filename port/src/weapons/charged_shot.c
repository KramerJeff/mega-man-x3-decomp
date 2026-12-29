#include "weapons/common.h"

ROUTINE(charged_shot_fly) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_hitbox(g, CHARGED_SHOT_FLY_DATA);
        start_anim(g, 0x01u);
    }
    move_object(g);
    step_anim(g);
}

ROUTINE(charged_shot_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_shot_leave_gun(g); break;
    case 2u: charged_shot_fly(g); break;
    default: break;
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_INVULNERABLE, 4u);
    }
}

ROUTINE(charged_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    charged_shot_run(g);
}

ROUTINE(charged_shot_deflect_begin) {
    move_to_hit_point(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 0x03u);
}

ROUTINE(charged_shot_deflect_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else {
        step_anim(g);
    }
}

ROUTINE(charged_shot_deflected) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_shot_deflect_begin(g); break;
    case 2u: charged_shot_deflect_end(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(charged_shot_hit_begin) {
    move_to_hit_point(g);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    draw_on_screen(g);
    start_anim(g, 0x02u);
}

ROUTINE(charged_shot_hit_fade) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(charged_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(charged_shot_hit) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: charged_shot_hit_begin(g); break;
    case 2u: charged_shot_hit_fade(g); break;
    case 4u: charged_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(update_charged_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: charged_shot_start(g); break;
    case 2u: charged_shot_run(g); break;
    case 4u: charged_shot_deflected(g); break;
    case 6u: charged_shot_pierce(g); break;
    case 8u: charged_shot_hit(g); break;
    default: break;
    }
    load_frame_tiles(g);
}

ROUTINE(charged_shot_start) {
    init_buster_shot(g);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y) + ram16(g, 2u));
    uint16_t value = 0u;
    if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
        value = 0x0600u;
    } else {
        value = 0xFA00u;
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    draw_on_screen(g);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_TILE_SET, 0x19u);
        set_obj8(g, OBJ_TILE_SET + 1u, 0xDCu);
        set_obj8(g, OBJ_SPRITE_SET, 0x0Eu);
    } else {
        set_obj8(g, OBJ_TILE_SET, 0x84u);
        set_obj8(g, OBJ_TILE_SET + 1u, 0xDDu);
        set_obj8(g, OBJ_SPRITE_SET, 0x4Du);
    }
    start_anim(g, 0u);
}

ROUTINE(charged_shot_leave_gun) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        start_anim(g, 0u);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) != 0u) {
            value = 0x0600u;
        } else {
            value = 0xFA00u;
        }
        set_obj16(g, OBJ_X_SPEED, value);
    }
    step_anim(g);
    place_buster_shot_at_muzzle(g);
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u && (ram8(g, WRAM_PLAYER_FRAME) & 0x7Fu) == 0x55u) {
        set_obj16(g, OBJ_Y, ram16(g, 2u) + obj16(g, OBJ_Y));
    }
    set_obj16(g, OBJ_HITBOX, (obj8(g, OBJ_FRAME_FLAGS) & 0x7Fu) + (uint16_t)CHARGED_SHOT_LEAVE_GUN_DATA);
}
