#include "helpers.h"

ROUTINE(update_vault_door) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: vault_door_start(g); break;
    case 2u:
    case 6u:
    case 8u: vault_door_run(g); break;
    case 4u: vault_door_open(g); break;
    case 0x0Au: vault_door_stunned(g); break;
    default: break;
    }
}

ROUTINE(vault_door_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)VAULT_DOOR_START_DATA);
    set_obj8(g, 0x34u, 1u);
    set_obj8(g, 0x35u, 0x10u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(vault_door_stunned) {
    run_enemy_stun(g);
}

ROUTINE(vault_door_run) {
    draw_on_screen(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        play_sound_centred(g, 0x20u);
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
}

ROUTINE(vault_door_open) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: vault_door_open_begin(g); break;
    case 2u: vault_door_explode(g); break;
    case 4u: vault_door_brighten(g); break;
    case 6u: vault_door_move_view(g); break;
    case 8u: vault_door_darken(g); break;
    case 0x0Au: vault_door_open_end(g); break;
    default: break;
    }
}

ROUTINE(vault_door_open_begin) {
    g->a = 0x1560u;
    force_walk_to_x(g);
    set_a8(g, 0xC0u);
    start_shake_y(g);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(vault_door_explode) {
    vault_door_spawn_blasts(g);
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_ram8(g, WRAM_FIXED_RED, 0xE0u);
        reg_write8(g, COLDATA, 0xE0u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        reg_write8(g, CGWSEL, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0x37u);
        reg_write8(g, CGADSUB, 0x37u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(vault_door_brighten) {
    uint16_t second_2 = g->y;
    vault_door_spawn_blasts(g);
    add_obj8(g, 0x35u, 1);
    set_ram8(g, WRAM_FIXED_RED, (obj8(g, 0x35u) >> 2) | 0xE0u);
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
    uint8_t index = 0u;
    if (ram8(g, WRAM_FIXED_RED) != 0xFFu) {
        index = second_2;
    } else {
        vault_door_clear_blocks(g);
        uint16_t second = g->y;
        set_obj8(g, 0x34u, 0x10u);
        set_obj8(g, OBJ_SUB_STATE, 6u);
        clear_shots(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(vault_door_move_view) {
    uint8_t index = 0u;
    if (obj8(g, 0x34u) == 0u) {
        uint16_t player_x = ram16(g, WRAM_PLAYER_X);
        set_ram16(g, WRAM_PLAYER_X, player_x + 2u);
        uint16_t camera_min_x = ram16(g, WRAM_CAMERA_MIN_X);
        uint16_t value = (camera_min_x + 2u) + ((player_x >= 0xFFFEu) ? 1u : 0u);
        set_ram16(g, WRAM_CAMERA_MIN_X, value);
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, value);
        uint16_t value_2 = (ram16(g, WRAM_CAMERA_MAX_X) + 2u) + (((uint32_t)camera_min_x + 2u + ((player_x >= 0xFFFEu) ? 1u : 0u) > 0xFFFFu) ? 1u : 0u);
        set_ram16(g, WRAM_CAMERA_MAX_X, value_2);
        set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, value_2);
        if (value_2 != 0x1600u) {
            index = (uint8_t)g->y;
        } else {
            vault_door_set_broken_blocks(g);
            uint16_t second = g->y;
            player_end_scene(g);
            set_obj8(g, 0x35u, 0x7Fu);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            index = second;
        }
    } else {
        add_obj8(g, 0x34u, -1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(vault_door_darken) {
    add_obj8(g, 0x35u, -1);
    set_ram8(g, WRAM_FIXED_RED, (obj8(g, 0x35u) >> 2) | 0xE0u);
    set_ram8(g, WRAM_FIXED_GREEN, ram8(g, WRAM_FIXED_RED));
    set_ram8(g, WRAM_FIXED_BLUE, ram8(g, WRAM_FIXED_RED));
    if (ram8(g, WRAM_FIXED_RED) == 0xE0u) {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
    }
}

ROUTINE(vault_door_open_end) {
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    reg_write8(g, CGADSUB, 0u);
    remove_object(g);
}

ROUTINE(vault_door_spawn_blasts) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, 0x34u, rom8(g, VAULT_DOOR_SPAWN_BLASTS_DATA_2 + obj8(g, OBJ_STEP)));
        play_sound_centred(g, 0x23u);
        random(g);
        uint8_t value_2 = ((uint8_t)g->a & 7u) << 2;
        set_ram16(g, 0u, obj16(g, OBJ_X) + rom16(g, VAULT_DOOR_SPAWN_BLASTS_DATA + value_2));
        uint16_t value = (obj16(g, OBJ_Y) + rom16(g, VAULT_DOOR_SPAWN_BLASTS_DATA + (uint8_t)(value_2 + 2u))) + (((uint32_t)obj16(g, OBJ_X) + rom16(g, VAULT_DOOR_SPAWN_BLASTS_DATA + value_2) > 0xFFFFu) ? 1u : 0u);
        set_ram16(g, 2u, value);
        set_ram16(g, 4u, 0x0508u);
        spawn_effect_at(g);
        add_obj8(g, OBJ_STEP, 1);
        if (obj8(g, OBJ_STEP) >= 4u) {
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
}

ROUTINE(vault_door_clear_blocks) {
    set_ram16(g, 8u, 0u);
    uint8_t index = 0u;
    do {
        set_ram16(g, 0u, rom16(g, VAULT_DOOR_CLEAR_BLOCKS_DATA + index));
        set_ram16(g, 2u, rom16(g, VAULT_DOOR_CLEAR_BLOCKS_DATA + (uint8_t)(index + 2u)));
        set_block_long(g);
        redraw_front_block_long(g);
        index = index + 4u;
    } while (index < 0x40u);
    g->y = index;
}

ROUTINE(vault_door_set_broken_blocks) {
    uint8_t index = 0u;
    do {
        set_ram16(g, 8u, rom16(g, VAULT_DOOR_SET_BROKEN_BLOCKS_DATA + index));
        set_ram16(g, 0u, rom16(g, VAULT_DOOR_CLEAR_BLOCKS_DATA + index));
        set_ram16(g, 2u, rom16(g, VAULT_DOOR_CLEAR_BLOCKS_DATA + (uint8_t)(index + 2u)));
        set_block_long(g);
        redraw_front_block_long(g);
        index = index + 4u;
    } while (index < 0x18u);
    g->y = index;
}
