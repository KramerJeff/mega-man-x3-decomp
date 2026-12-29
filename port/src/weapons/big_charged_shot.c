#include "weapons/common.h"

ROUTINE(big_charged_shot_fly) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        set_speed_by_facing(g, 0x0800u);
        start_anim(g, 0x01u);
    } else {
        move_object_x(g);
        step_anim(g);
    }
}

ROUTINE(big_charged_shot_pierce) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    big_charged_shot_run(g);
}

ROUTINE(big_charged_shot_hit_begin) {
    move_to_hit_point(g);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    draw_on_screen(g);
    start_anim(g, 0x02u);
    load_frame_tiles(g);
}

ROUTINE(big_charged_shot_hit_fade) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
    draw_on_screen(g);
    load_frame_tiles(g);
    step_anim(g);
}

ROUTINE(big_charged_shot_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(big_charged_shot_hit) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: big_charged_shot_hit_begin(g); break;
    case 2u: big_charged_shot_hit_fade(g); break;
    case 4u: big_charged_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(big_charged_shot_deflect_begin) {
    move_to_hit_point(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 0x03u);
}

ROUTINE(big_charged_shot_deflect_end) {
    if (obj8(g, OBJ_FRAME_FLAGS) >= 0x80u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    } else {
        step_anim(g);
    }
}

ROUTINE(big_charged_shot_deflected) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: big_charged_shot_deflect_begin(g); break;
    case 2u: big_charged_shot_deflect_end(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(update_big_charged_shot) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: big_charged_shot_start(g); break;
    case 2u: big_charged_shot_run(g); break;
    case 4u: big_charged_shot_deflected(g); break;
    case 6u: big_charged_shot_pierce(g); break;
    case 8u: big_charged_shot_hit(g); break;
    default: break;
    }
}

ROUTINE(big_charged_shot_start) {
    set_a8(g, 0u);
    spend_weapon_energy_long(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 2u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_at_muzzle_long(g);
    set_obj8(g, OBJ_TILE_SET, rom8(g, BIG_CHARGED_SHOT_START_DATA + obj8(g, OBJ_PARAM)));
    set_obj8(g, OBJ_TILE_SET + 1u, rom8(g, BIG_CHARGED_SHOT_START_DATA_2 - 3u + obj8(g, OBJ_PARAM)));
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, BIG_CHARGED_SHOT_START_DATA_2 + (obj8(g, OBJ_PARAM) >> 1)));
}

ROUTINE(big_charged_shot_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: big_charged_shot_leave_gun(g); break;
    case 2u: big_charged_shot_fly(g); break;
    default: break;
    }
    load_frame_tiles(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_INVULNERABLE, 4u);
    } else if ((ram8(g, WRAM_TASK_FRAMES) & 3u) == 0u) {
        big_charged_shot_spawn_trail(g);
        add_obj8(g, 0x37u, 1);
    }
    set_obj16(g, OBJ_HITBOX, (((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) << 2) + (uint16_t)BIG_CHARGED_SHOT_DEFLECT_END_DATA) + ((((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) & 0x4000u) != 0u) ? 1u : 0u));
}

ROUTINE(big_charged_shot_leave_gun) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        start_anim(g, 0u);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_STEP, 0u);
    }
    step_anim(g);
    place_shot_at_muzzle_long(g);
}

ROUTINE(place_shot_at_x_muzzle_unused) {
    place_shot_at_x_muzzle(g);
}

ROUTINE(big_charged_shot_spawn_trail) {
    if ((int8_t)(ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT) - 0x10u) < 0) {
        find_effect_slot(g);
        if (g->z) {
            set_near8(g, g->x, 0x88u);
            set_near8(g, g->x + OBJ_TYPE, 0x34u);
            set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x37u));
            set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            set_near8(g, g->x + OBJ_GROUP, 0u);
            set_near16(g, g->x + OBJ_SPAWN_FLAG, g->dp);
            set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        }
    }
}
