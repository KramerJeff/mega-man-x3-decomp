#include "helpers.h"

ROUTINE(update_armour_piece) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: armour_piece_start(g); break;
    case 2u: armour_piece_run(g); break;
    case 4u: armour_piece_remove(g); break;
    default: break;
    }
}

ROUTINE(armour_piece_start) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: armour_piece_load(g); break;
    case 2u: armour_piece_wait_load(g); break;
    case 4u: armour_piece_appear(g); break;
    default: break;
    }
}

ROUTINE(armour_piece_load) {
    if (obj8(g, OBJ_STEP) != 0u) {
        armour_piece_appear(g);
        return;
    }
    set_obj8(g, 0x34u, 4u);
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_a8(g, obj8(g, OBJ_PARAM));
    armour_piece_load_graphics(g);
}

ROUTINE(armour_piece_wait_load) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(armour_piece_appear) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, ARMOUR_PIECE_APPEAR_DATA + (uint8_t)((obj8(g, OBJ_PARAM) & 3u) << 1)));
    set_obj8(g, OBJ_GROUP, 0x98u);
    set_obj8(g, OBJ_ATTR, (((ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | ram8(g, 0x18300u + rom8(g, ARMOUR_PIECE_APPEAR_DATA_2 + (uint8_t)((obj8(g, OBJ_PARAM) & 3u) << 1)))) | 0x30u) & 0xF1u);
    set_obj8(g, 0x35u, obj8(g, OBJ_ATTR));
    g->y = 0x00E4u;
    load_palette_set(g);
    set_obj8(g, 0x36u, 0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y) - 0x0040u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
}

ROUTINE(armour_piece_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, 0x35u));
    armour_piece_animate(g);
    draw_on_screen(g);
}

ROUTINE(armour_piece_animate) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        if (obj8(g, OBJ_STEP) == 0u) {
            play_sound_here(g, 0x2Bu);
        }
        start_anim(g, obj8(g, OBJ_STEP));
        return;
    }
    step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        if (obj8(g, OBJ_PARAM) == 8u) {
            add_obj8(g, 0x36u, 1);
            if ((int8_t)(obj8(g, 0x36u) - 4u) < 0) {
                set_obj8(g, OBJ_SPRITE_SET, rom8(g, ARMOUR_PIECE_APPEAR_DATA + (uint8_t)(obj8(g, 0x36u) << 1)));
                set_a8(g, obj8(g, 0x36u));
                armour_piece_load_graphics(g);
                start_anim(g, 2u);
                index = (uint8_t)g->y;
                g->y = index;
                return;
            }
        }
        set_obj8(g, OBJ_STATE, 4u);
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
        g->y = index;
        return;
    }
    g->y = 0x00A0u;
    load_palette_set(g);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: armour_piece_give_head(g); break;
    case 2u: armour_piece_give_arm(g); break;
    case 4u: armour_piece_give_body(g); break;
    case 6u: armour_piece_give_legs(g); break;
    case 8u:
    case 0x0Cu:
    case 0x0Eu: armour_piece_give_chip(g); break;
    case 0x0Au:
    case 0x10u: armour_piece_give_arm_chip(g); break;
    default: break;
    }
}

ROUTINE(armour_piece_remove) {
    g->y = 0x00A0u;
    load_palette_set(g);
    remove_object(g);
}

ROUTINE(armour_piece_load_graphics) {
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, (((uint8_t)g->a & 3u) + 0x60u) << 1);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    start_load_graphics_set_long(g);
    g->dp = own_page;
}

ROUTINE(armour_piece_give_head) {
    set_ram8(g, WRAM_PLAYER_SPRITE_SET, 0x18u);
    set_ram8(g, WRAM_ARMOUR, ram8(g, WRAM_ARMOUR) | rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + obj8(g, OBJ_PARAM)));
}

ROUTINE(armour_piece_give_arm) {
    add_ram8(g, 0x0AE8u, 1);
    set_ram8(g, 0x0AF2u, 0u);
    set_ram8(g, 0x0AF3u, 0u);
    set_ram8(g, 0x0AE9u, 0u);
    set_ram8(g, 0x0AF8u, 0x5Du);
    set_ram8(g, WRAM_ARMOUR, ram8(g, WRAM_ARMOUR) | rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + obj8(g, OBJ_PARAM)));
}

ROUTINE(armour_piece_give_body) {
    add_ram8(g, 0x0B08u, 1);
    set_ram8(g, 0x0B12u, 0u);
    set_ram8(g, 0x0B13u, 1u);
    set_ram8(g, 0x0B09u, 0u);
    set_ram8(g, 0x0B18u, 0x5Du);
    set_ram8(g, WRAM_ARMOUR, ram8(g, WRAM_ARMOUR) | rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + obj8(g, OBJ_PARAM)));
}

ROUTINE(armour_piece_give_legs) {
    add_ram8(g, 0x0B28u, 1);
    set_ram8(g, 0x0B32u, 0u);
    set_ram8(g, 0x0B33u, 2u);
    set_ram8(g, 0x0B29u, 0u);
    set_ram8(g, 0x0B38u, 0x5Du);
    set_ram8(g, WRAM_ARMOUR, ram8(g, WRAM_ARMOUR) | rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + obj8(g, OBJ_PARAM)));
}

ROUTINE(armour_piece_give_arm_chip) {
    set_ram8(g, WRAM_HYPER_ENERGY + 1u, ram8(g, WRAM_HYPER_ENERGY + 1u) | 0xFFu);
    set_ram8(g, WRAM_PLAYER_SHOT_CONTROL, ram8(g, WRAM_PLAYER_SHOT_CONTROL) | 2u);
    armour_piece_give_chip(g);
}

ROUTINE(armour_piece_give_chip) {
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) | rom8(g, ARMOUR_PIECE_GIVE_LEGS_DATA + obj8(g, OBJ_PARAM)));
}
