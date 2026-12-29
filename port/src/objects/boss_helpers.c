#include "helpers.h"

ROUTINE(spawn_blast_at_offset) {
    set_ram16(g, 4u, g->a);
    uint16_t value = 0u;
    if (((uint8_t)g->a & 0x80u) == 0u) {
        value = (uint8_t)g->a;
    } else {
        value = (uint8_t)g->a | 0xFF00u;
    }
    set_ram16(g, 0u, value + obj16(g, OBJ_X));
    uint16_t value_2 = 0u;
    if ((ram8(g, 5u) & 0x80u) == 0u) {
        value_2 = ram8(g, 5u);
    } else {
        value_2 = ram8(g, 5u) | 0xFF00u;
    }
    set_ram16(g, 2u, value_2 + obj16(g, OBJ_Y));
    set_ram16(g, 4u, 0x0508u);
    spawn_effect_at(g);
    play_sound_here(g, 0x23u);
}

ROUTINE(check_in_flood_water) {
    set_ram16(g, 2u, g->a);
    uint16_t value = 0u;
    if (ram8(g, WRAM_STAGE) != 4u) {
        if (ram8(g, WRAM_STAGE) != 0x0Bu) {
            value = ram8(g, WRAM_STAGE);
            g->a = value;
            g->c = false;
            return;
        }
        if (ram16(g, WRAM_CAMERA_X) >= 0x1000u) {
            set_ram16(g, 0u, 0x0200u);
        } else {
            set_ram16(g, 0u, 0x0830u);
        }
    } else {
        set_ram16(g, 0u, 0x03C0u);
    }
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) == 0u) {
        value = ram16(g, WRAM_SCENE_VARS);
    } else {
        if (((uint16_t)(ram16(g, 2u) - ram16(g, 0u)) & 0x8000u) == 0u) {
            g->a = ram16(g, 2u);
            g->c = true;
            return;
        }
        value = ram16(g, 2u);
    }
    g->a = value;
    g->c = false;
}

ROUTINE(blink_boss_after_hit) {
    if (obj8(g, 0x37u) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
        return;
    }
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    if (((ram8(g, WRAM_FRAME_COUNTER) >> 1) & 1u) != 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    }
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
        set_obj8(g, OBJ_WEAKNESS, ram8(g, WRAM_SCENE_VARS + 4u));
    }
    g->c = ((ram8(g, WRAM_FRAME_COUNTER) >> 1) & 1u) != 0u;
}

ROUTINE(spawn_moving_smoke) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_STATE, 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 0x10u);
        set_near8(g, g->x + OBJ_STEP, 0u);
        set_near8(g, g->x + OBJ_ATTR, 0x24u);
        set_near8(g, g->x + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, g->x + OBJ_LAYER, 2u);
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        uint16_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            value = ram16(g, 0u);
        } else {
            value = 0u - ram16(g, 0u);
        }
        set_near16(g, g->x + OBJ_X, value + obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, ram16(g, 2u) + obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_X_SPEED, ram16(g, 4u));
        set_near16(g, g->x + OBJ_Y_SPEED, ram16(g, 6u));
        uint16_t own_page = g->dp;
        g->dp = g->x;
        g->a = (high_byte(g->x) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(save_boss_palettes) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCB60u, 0x000000u + 0x0320u, 0x00E0u);
    g->db = 0x7Fu;
    copy_bytes(g, 0x7F0000u + 0xCCC0u, 0x000000u + 0x0480u, 0x0040u);
    g->db = 0x7Fu;
    g->db = own_bank;
    g->y = 0xCD00u;
}

ROUTINE(step_palette_to_target) {
    set_ram16(g, 0x0Au, 0u);
    uint16_t index = g->x;
    uint16_t index_2 = ram16(g, 8u);
    uint16_t value = 0u;
    uint16_t value_2 = 0u;
    uint16_t value_3 = 0u;
    uint16_t value_4 = 0u;
    for (;;) {
        set_ram16(g, 0u, 0u);
        if (ram16(g, 0x1C940u + index) != ram16(g, WRAM_PALETTE + index)) {
            set_ram16(g, 2u, ram16(g, 0x1C940u + index));
            set_ram16(g, 4u, ram8(g, 0x1C940u + index) & 0x1Fu);
            set_ram16(g, 6u, ram16(g, WRAM_PALETTE + index));
            if ((ram8(g, WRAM_PALETTE + index) & 0x1Fu) == ram16(g, 4u)) {
                value = ram8(g, WRAM_PALETTE + index) & 0x1Fu;
            } else if ((ram8(g, WRAM_PALETTE + index) & 0x1Fu) < ram16(g, 4u)) {
                value = (ram8(g, WRAM_PALETTE + index) & 0x1Fu) + 1u;
            } else {
                value = (ram8(g, WRAM_PALETTE + index) & 0x1Fu) - 1u;
            }
            set_ram16(g, 0u, value);
            set_ram16(g, 4u, ram16(g, 2u) & 0x03E0u);
            if ((ram16(g, 6u) & 0x03E0u) == ram16(g, 4u)) {
                value_2 = ram16(g, 6u) & 0x03E0u;
            } else if ((ram16(g, 6u) & 0x03E0u) < ram16(g, 4u)) {
                value_2 = (ram16(g, 6u) & 0x03E0u) + 0x0020u;
            } else {
                value_2 = (ram16(g, 6u) & 0x03E0u) - 0x0020u;
            }
            set_ram16(g, 0u, value_2 | ram16(g, 0u));
            set_ram16(g, 4u, ram16(g, 2u) & 0x7C00u);
            if ((ram16(g, 6u) & 0x7C00u) == ram16(g, 4u)) {
                value_3 = ram16(g, 6u) & 0x7C00u;
            } else if ((ram16(g, 6u) & 0x7C00u) < ram16(g, 4u)) {
                value_3 = (ram16(g, 6u) & 0x7C00u) + 0x0400u;
            } else {
                value_3 = (ram16(g, 6u) & 0x7C00u) - 0x0400u;
            }
            set_ram16(g, WRAM_PALETTE + index, value_3 | ram16(g, 0u));
            value_4 = ram16(g, WRAM_PALETTE + index);
        } else {
            add_ram16(g, 0x0Au, 1);
            value_4 = ram16(g, 0x1C940u + index);
        }
        if ((uint16_t)(index_2 - 1u) == 0u) {
            break;
        }
        index = index + 2u;
        index_2 = index_2 - 1u;
    }
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
    if (ram8(g, 8u) == ram8(g, 0x0Au)) {
        g->a = (high_byte(value_4) << 8) | ram8(g, 8u);
        g->y = index_2 - 1u;
        g->c = false;
        return;
    }
    g->a = (high_byte(value_4) << 8) | ram8(g, 8u);
    g->y = index_2 - 1u;
    g->c = true;
}

ROUTINE(boss_death_begin) {
    uint16_t second = g->y;
    set_ram8(g, WRAM_FIXED_RED, 0u);
    set_ram8(g, WRAM_FIXED_GREEN, 0u);
    set_ram8(g, WRAM_FIXED_BLUE, 0u);
    set_obj8(g, 0x34u, 0u);
    add_obj8(g, 0x3Au, 1);
    add_obj8(g, 0x3Au, 1);
    set_obj8(g, 0x39u, 0x3Cu);
    set_ram8(g, WRAM_BOSS_OBJECT, 0u);
    set_ram8(g, WRAM_BOSS_OBJECT + 1u, 0u);
    player_enter_door(g);
    set_ram8(g, WRAM_PAUSE_OFF, 0x7Fu);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, 0x38u));
    g->y = (uint8_t)second;
    draw_on_screen(g);
}

ROUTINE(count_owned_weapons) {
    uint8_t index = 0x0Eu;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    for (;;) {
        if ((ram8(g, WRAM_SUB_TANKS + 4u + index) | ram8(g, WRAM_WEAPON_ENERGY + index)) == 0u) {
            index_3 = index_2;
        } else {
            index_3 = index_2 + 1u;
        }
        index = index - 2u;
        if ((index & 0x80u) != 0u) {
            break;
        }
        index_2 = index_3;
    }
    set_a8(g, index_3);
    g->y = index_3;
}
