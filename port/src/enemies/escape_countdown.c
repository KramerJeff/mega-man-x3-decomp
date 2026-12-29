#include "helpers.h"

ROUTINE(update_escape_countdown) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: escape_countdown_start(g); break;
    case 2u: escape_countdown_run(g); break;
    case 4u: escape_countdown_remove(g); break;
    case 6u: escape_countdown_caught(g); break;
    case 8u: escape_countdown_resume(g); break;
    case 0x0Au: escape_countdown_stunned(g); break;
    default: break;
    }
}

ROUTINE(escape_countdown_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    escape_countdown_load_target_palettes(g);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: escape_countdown_start_ones(g); break;
    case 2u: escape_countdown_start_tens(g); break;
    default: break;
    }
}

ROUTINE(escape_countdown_start_ones) {
    set_ram16(g, 0x1CDA4u, 0x0BB8u);
    set_obj16(g, 0x34u, 0x003Cu);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x36u, 0u);
    escape_countdown_load_digits(g);
    escape_countdown_spawn_tens(g);
}

ROUTINE(escape_countdown_start_tens) {
    set_obj16(g, 0x34u, 0x003Cu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x36u, 5u);
}

ROUTINE(escape_countdown_caught) {
    set_obj8(g, OBJ_STATE, 2u);
    escape_countdown_run(g);
}

ROUTINE(escape_countdown_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    escape_countdown_run(g);
}

ROUTINE(escape_countdown_stunned) {
    set_obj8(g, OBJ_STATE, 2u);
    escape_countdown_run(g);
}

ROUTINE(escape_countdown_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: escape_countdown_count_ones(g); break;
    case 2u: escape_countdown_count_tens(g); break;
    default: break;
    }
    draw_on_screen(g);
    escape_countdown_spawn_random_blast(g);
}

ROUTINE(escape_countdown_remove) {
    remove_object(g);
}

ROUTINE(escape_countdown_count_ones) {
    escape_countdown_sound_alarm(g);
    if (obj8(g, 0x37u) == 0u) {
        add_ram16(g, 0x1CDA4u, -1);
        if (ram16(g, 0x1CDA4u) == 0u) {
            add_obj8(g, 0x36u, -1);
            set_ram16(g, 2u, 0u);
            set_a8(g, obj8(g, 0x36u));
            escape_countdown_draw_digit(g);
            if ((ram8(g, WRAM_SCENE_VARS + 10u) & 2u) == 0u) {
                set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
                damage_player_quietly(g);
            }
            set_obj8(g, 0x37u, 1u);
            return;
        }
        add_obj16(g, 0x34u, -1);
        if (obj16(g, 0x34u) == 0u) {
            set_obj16(g, 0x34u, 0x003Cu);
            add_obj8(g, 0x36u, -1);
            if ((obj8(g, 0x36u) & 0x80u) != 0u) {
                set_obj8(g, 0x36u, 9u);
            }
        }
    }
    set_ram16(g, 2u, 0u);
    set_a8(g, obj8(g, 0x36u));
    escape_countdown_draw_digit(g);
}

ROUTINE(escape_countdown_count_tens) {
    escape_countdown_flash_palettes(g);
    if (obj8(g, 0x37u) == 0u) {
        add_obj16(g, 0x34u, -1);
        if (obj16(g, 0x34u) == 0u) {
            set_obj16(g, 0x34u, 0x0258u);
            add_obj8(g, 0x36u, -1);
            if (obj8(g, 0x36u) == 0u) {
                set_obj8(g, 0x37u, 1u);
                return;
            }
        }
    }
    set_ram16(g, 2u, 1u);
    set_a8(g, obj8(g, 0x36u));
    escape_countdown_draw_digit(g);
}

ROUTINE(escape_countdown_spawn_tens) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x40u);
        set_near8(g, g->x + OBJ_PARAM, 1u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) - 0x0010u);
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
    g->y = (uint8_t)second;
}

ROUTINE(escape_countdown_spawn_random_blast) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 0x0Fu) != 0u) {
        index = (uint8_t)g->y;
    } else {
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (!g->z) {
            index = second;
        } else {
            set_near8(g, slot, near8(g, slot) + 1u);
            set_near8(g, slot + OBJ_TYPE, 0x10u);
            set_near8(g, slot + OBJ_TILE_BASE, 0u);
            set_near8(g, slot + OBJ_SPRITE_SET, 8u);
            set_near8(g, slot + OBJ_ATTR, 0x24u);
            set_near8(g, slot + OBJ_STATE, 1u);
            random(g);
            set_near16(g, slot + OBJ_X, ram8(g, WRAM_RANDOM_SEED + 1u) + ram16(g, WRAM_CAMERA_X));
            random(g);
            set_near16(g, slot + OBJ_Y, ram8(g, WRAM_RANDOM_SEED + 1u) + ram16(g, WRAM_CAMERA_Y));
            uint16_t own_page = g->dp;
            g->dp = slot;
            g->a = (high_byte(slot) << 8) | 5u;
            set_anim(g);
            g->dp = own_page;
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(escape_countdown_load_target_palettes) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xC960u, 0x060000u + (uint16_t)ESCAPE_COUNTDOWN_LOAD_TARGET_PALETTES_DATA, 0x00E0u);
    g->db = 0x7Fu;
    g->db = own_bank;
    g->y = 0x0040u;
}

ROUTINE(escape_countdown_flash_palettes) {
    uint8_t index = 0u;
    if (rom16(g, ESCAPE_COUNTDOWN_FLASH_PALETTES_DATA + obj8(g, 0x38u)) != ram16(g, 0x1CDA4u)) {
        index = obj8(g, 0x38u);
    } else {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
        set_ram16(g, 8u, 0x0070u);
        g->x = 0x0020u;
        step_palette_to_target(g);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 0x80u);
        add_obj8(g, 0x38u, 1);
        add_obj8(g, 0x38u, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(escape_countdown_load_digits) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, 0xCAu);
    start_load_graphics_set_long(g);
    g->dp = own_page;
    set_ram8(g, WRAM_MAIN_LAYERS, 0x17u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_ram16(g, WRAM_BG3_X, 0u);
    set_ram16(g, WRAM_MESSAGE_FLAGS + 2u, 0x00CAu);
}

ROUTINE(escape_countdown_sound_alarm) {
    if (rom16(g, ESCAPE_COUNTDOWN_SOUND_ALARM_DATA + obj8(g, 0x39u)) == ram16(g, 0x1CDA4u)) {
        play_sound_centred(g, 0x55u);
        add_obj8(g, 0x39u, 1);
        add_obj8(g, 0x39u, 1);
    }
}

ROUTINE(escape_countdown_draw_digit) {
    uint16_t own_page = g->dp;
    set_ram8(g, 0u, (uint8_t)g->a);
    g->dp = 0u;
    set_ram16(g, 0x10u, rom16(g, ESCAPE_COUNTDOWN_DRAW_DIGIT_DATA + (uint8_t)((uint8_t)g->a << 1)));
    uint8_t index = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    uint8_t index_2 = 0u;
    while (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_2) != 0u) {
        set_ram8(g, 0u, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_2));
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + index, ram8(g, 0u));
        set_ram8(g, WRAM_TILEMAP_QUEUE + index, 0x81u);
        set_ram16(g, WRAM_TILEMAP_QUEUE + (uint8_t)(index + 1u), mem16(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + (uint8_t)(index_2 + 1u)) - ram16(g, 2u));
        uint8_t index_3 = index + 4u;
        uint8_t index_4 = index_2 + 3u;
        do {
            set_ram8(g, WRAM_TILEMAP_QUEUE + index_3, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_4));
            add_ram8(g, 0u, -1);
            index_3 = index_3 + 1u;
            index_4 = index_4 + 1u;
        } while (ram8(g, 0u) != 0u);
        index = index_3;
        index_2 = index_4;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, index);
    g->dp = own_page;
    g->y = index_2;
}
