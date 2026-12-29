#include "helpers.h"

ROUTINE(update_spinning_blade) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: spinning_blade_start(g); break;
    case 2u: spinning_blade_run(g); break;
    case 4u:
    case 6u:
    case 8u: spinning_blade_break(g); break;
    case 0x0Au: spinning_blade_remove(g); break;
    default: break;
    }
}

ROUTINE(spinning_blade_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x7Fu) | 6u);
        place_shot_at_muzzle_long(g);
        set_ram8(g, 0u, obj8(g, OBJ_TYPE));
        set_a8(g, 1u);
        spinning_blade_spawn_second(g);
    }
    set_obj8(g, OBJ_SPRITE_SET, 0x0Cu);
    start_anim(g, 0u);
    uint16_t second = g->y;
    set_obj8(g, 0x38u, 0x1Eu);
    set_a8(g, 0xE0u);
    negate_if_mirrored(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a);
    set_a8(g, 0x10u);
    negate_if_upside_down(g);
    set_obj8(g, OBJ_Y_ACCEL, (uint8_t)g->a);
    play_sound_centred(g, 0x3Fu);
    g->a = 0xFC00u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    g->a = 0u;
    negate_if_upside_down(g);
    set_obj16(g, OBJ_Y_SPEED, g->a);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPINNING_BLADE_START_DATA_2);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SPINNING_BLADE_START_DATA);
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) != 0u) {
        index = second;
    } else {
        load_frame_tiles(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(spinning_blade_spawn_second) {
    set_ram8(g, 1u, (uint8_t)g->a);
    find_shot_slot(g);
    if (!g->z) {
        return;
    }
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    set_near8(g, g->x, 1u);
    set_near8(g, g->x + OBJ_TYPE, ram8(g, 0u));
    set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x80u);
    set_near8(g, g->x + OBJ_PARAM, ram8(g, 1u));
    set_near8(g, g->x + OBJ_STATE, 0u);
    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    g->a = near16(g, g->x + OBJ_Y);
}

ROUTINE(spinning_blade_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u:
    case 2u: spinning_blade_fly(g); break;
    default: break;
    }
}

ROUTINE(spinning_blade_fly) {
    move_brake_both_signed(g);
    if ((obj16(g, OBJ_GROUP) & 0x8000u) != 0u) {
        if (((uint16_t)(0x00C0u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0x00C0u);
        }
    } else if (((uint16_t)(0xFF40u - obj16(g, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y_SPEED, 0xFF40u);
    }
    if (obj16(g, OBJ_X_SPEED) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(spinning_blade_fly_timer_unused) {
    add_obj8(g, 0x38u, -1);
    if (obj8(g, 0x38u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(spinning_blade_break) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    spawn_explosion(g);
    if ((int8_t)(ram8(g, WRAM_PLAYER_SHOT_TRAIL_COUNT) - 0x0Au) < 0) {
        set_ram8(g, 0u, 4u);
        set_ram8(g, 1u, obj8(g, OBJ_ATTR) & 0xC0u);
        set_a8(g, 1u);
        spawn_shot_debris(g);
        set_a8(g, 2u);
        spawn_shot_debris(g);
        spawn_shot_debris(g);
    }
}

ROUTINE(spinning_blade_remove) {
    play_sound_centred(g, 0x39u);
    set_obj8(g, OBJ_PARAM, 0u);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    remove_enemy(g);
}
