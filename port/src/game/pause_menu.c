#include "game/common.h"

#define MODE 0x01u
#define SELECTED 0x38u
#define LEG_PAGE 0x1818u
#define BODY_PAGE 0x1838u
#define ARM_PAGE 0x1858u
#define HELMET_PAGE 0x1878u
#define PORTRAIT_PAGE 0x1898u
#define FRAME_PAGE 0x18B8u
#define SAVED_MAIN 0x15u
#define SAVED_SUB 0x16u
#define SAVED_WINDOW_BG12 0x19u
#define SAVED_WINDOW_BG34 0x1Au
#define SAVED_WINDOW_OBJ 0x1Bu
#define SAVED_COLOUR_SELECT 0x1Cu
#define SAVED_COLOUR_MATH 0x1Du
#define SAVED_BG_MODE 0x1Eu
#define SAVED_FIXED_RED 0x1Fu
#define SAVED_FIXED_GREEN 0x20u
#define SAVED_FIXED_BLUE 0x21u
#define SAVED_PLAYER_VISIBLE 0x22u
#define SAVED_VISIBLE_1 0x23u
#define SAVED_VISIBLE_2 0x24u
#define SAVED_VISIBLE_3 0x25u
#define SAVED_NMI_MODE 0x26u
#define SAVED_MOSAIC 0x2Fu
#define SAVED_HDMA 0x1B600u
#define SAVED_HDMA_TABLE 0x1B680u
#define ROM_BANK 0x060000u
#define VMAIN_ADDRESS 0x2115u
#define VMADDL_ADDRESS 0x2116u
#define VMDATAL_ADDRESS 0x2118u
#define VMDATAH_ADDRESS 0x2119u
#define VMDATAHREAD_ADDRESS 0x213Au
#define MDMAEN_ADDRESS 0x420Bu
#define HDMAEN_ADDRESS 0x420Cu
#define DMAP0_ADDRESS 0x4300u
#define BBAD0_ADDRESS 0x4301u
#define A1T0L_ADDRESS 0x4302u
#define A1B0_ADDRESS 0x4304u
#define DAS0L_ADDRESS 0x4305u

typedef struct {
    uint32_t ram;
    uint32_t field;
} Kept;

static const Kept KEPT_DISPLAY[] = {
    {WRAM_MAIN_LAYERS, SAVED_MAIN},
    {WRAM_SUB_LAYERS, SAVED_SUB},
    {WRAM_WINDOW_BG12, SAVED_WINDOW_BG12},
    {WRAM_WINDOW_BG34, SAVED_WINDOW_BG34},
    {WRAM_WINDOW_OBJ, SAVED_WINDOW_OBJ},
    {WRAM_MOSAIC, SAVED_MOSAIC},
    {WRAM_COLOUR_SELECT, SAVED_COLOUR_SELECT},
    {WRAM_COLOUR_MATH, SAVED_COLOUR_MATH},
    {WRAM_BG_MODE, SAVED_BG_MODE},
    {WRAM_FIXED_RED, SAVED_FIXED_RED},
    {WRAM_FIXED_GREEN, SAVED_FIXED_GREEN},
    {WRAM_FIXED_BLUE, SAVED_FIXED_BLUE},
    {WRAM_NMI_MODE, SAVED_NMI_MODE},
    {WRAM_PLAYER_VISIBLE, SAVED_PLAYER_VISIBLE},
    {0x0AF6u, SAVED_VISIBLE_1},
    {0x0B16u, SAVED_VISIBLE_2},
    {0x0B36u, SAVED_VISIBLE_3},
};

static void copy_ram(Game *g, uint32_t to, uint32_t from, uint32_t size) {
    uint32_t i;
    for (i = 0u; i < size; i++) {
        set_ram8(g, to + i, ram8(g, from + i));
    }
}

static void menu_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_queue_centred_long(g);
}

ROUTINE(pause_menu_open) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: pause_menu_load(g); break;
    case 2u: pause_menu_fade_in(g); break;
    default: break;
    }
}

ROUTINE(pause_menu_load) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xBC00u, 0x000000u + 0x0300u, 0x0200u);
    g->db = 0x7Fu;
    g->db = own_bank;
    set_obj16(g, OBJ_HEALTH, 0u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y));
    set_ram16(g, WRAM_CAMERA_X, 0u);
    set_ram16(g, WRAM_CAMERA_Y, 0u);
    set_obj16(g, OBJ_INVULNERABLE, ram16(g, WRAM_BG3_Y));
    set_obj16(g, OBJ_TILE_SET + 1u, ram16(g, WRAM_BG3_X));
    set_ram16(g, WRAM_BG1_X, 0u);
    set_ram16(g, WRAM_BG2_X, 0u);
    set_ram16(g, WRAM_BG1_Y, 0u);
    set_ram16(g, WRAM_BG2_Y, 0u);
    set_obj8(g, 0x3Cu, ram8(g, WRAM_MAIN_LAYERS));
    set_obj8(g, 0x3Eu, ram8(g, WRAM_BG3_MAP));
    save_hdma(g);
    save_display(g);
    set_obj8(g, 0x3Au, ram8(g, WRAM_HEALTH_BAR_STATE));
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 6u);
    load_pause_graphics(g);
    set_obj8(g, OBJ_TYPE, ram8(g, WRAM_PLAYER_WEAPON));
    set_obj8(g, 0x35u, obj8(g, OBJ_TYPE));
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, OBJ_FLOOR_TILE, 0u);
    start_menu_highlight(g);
    update_menu_highlight(g);
    uint8_t own_bank_2 = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)PAUSE_MENU_LOAD_DATA, 7u);
    g->db = 0u;
    copy_bytes(g, 0x7F0000u + 0xC840u, 0x000000u + 0x1818u, 0x00E0u);
    g->db = 0x7Fu;
    g->db = own_bank_2;
    g->y = rom8(g, PAUSE_MENU_LOAD_DATA_2 + (ram8(g, WRAM_PLAYER_CHARACTER) >> 1));
    queue_uploads_long(g);
    set_ram8(g, 0x1819u, 0u);
    set_ram8(g, 0x1839u, 0u);
    set_ram8(g, 0x1859u, 0u);
    set_ram8(g, 0x1879u, 0u);
    set_ram8(g, 0x1899u, 0u);
    set_ram8(g, 0x18B9u, 0u);
    set_ram8(g, 0x18D9u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    draw_pause_parts(g);
}

ROUTINE(pause_menu_fade_in) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    g->x = 1u;
    g->y = 2u;
    fade_in_step(g);
    g->dp = own_page;
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0u);
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 0x40u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 0u);
        draw_pause_parts(g);
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 0x10u);
    add_obj8(g, 0x34u, 1);
    set_obj8(g, 0x38u, 2u);
    set_obj8(g, 0x3Du, 0x3Cu);
    draw_pause_parts(g);
}

ROUTINE(pause_menu_choose) {
    draw_pause_parts(g);
    pause_menu_check_side_buttons(g);
    if (obj8(g, 0x34u) != 0u || (ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x10u) == 0u || (int8_t)(obj8(g, OBJ_SUB_STATE) - 6u) >= 0) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: pause_menu_weapons(g); break;
        case 2u: pause_menu_sub_tanks(g); break;
        case 4u: pause_menu_exit(g); break;
        case 6u: pause_menu_slide_to_call(g); break;
        case 8u: pause_menu_call_choose(g); break;
        case 0x0Au:
        case 0x12u: pause_menu_call_wait_text(g); break;
        case 0x0Cu:
        case 0x14u: pause_menu_call_switch(g); break;
        case 0x0Eu: pause_menu_slide_back(g); break;
        case 0x10u: pause_menu_call_forced(g); break;
        default: break;
        }
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) == 4u) {
        check_exit_allowed(g);
        if (g->z) {
            return;
        }
        add_obj8(g, OBJ_HEALTH, 1);
        play_sound_centred(g, 0x1Du);
        uint16_t own_page = g->dp;
        g->dp = 0u;
        set_a8(g, 0x3Cu);
        task_wait(g);
        g->dp = own_page;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(pause_menu_check_side_buttons) {
    uint8_t value = 0u;
    if ((int8_t)(obj8(g, OBJ_SUB_STATE) - 6u) >= 0) {
        value = obj8(g, OBJ_SUB_STATE);
    } else {
        if ((ram8(g, WRAM_PLAYER_PAD_PRESSED) & 0x10u) != 0u) {
            set_obj8(g, 0x37u, obj8(g, OBJ_SUB_STATE));
            set_obj8(g, 0x38u, obj8(g, OBJ_STEP));
            add_obj8(g, 0x34u, 1);
            set_obj8(g, OBJ_SUB_STATE, 6u);
            set_obj8(g, OBJ_STEP, 0u);
            return;
        }
        value = ram8(g, WRAM_PLAYER_PAD_PRESSED);
    }
    if (value == 8u && (ram8(g, WRAM_PLAYER_PAD_PRESSED) & 0x20u) != 0u) {
        add_obj8(g, 0x34u, 1);
        set_obj8(g, OBJ_SUB_STATE, 0x0Eu);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

ROUTINE(pause_menu_weapons) {
    set_obj8(g, 0x36u, obj8(g, OBJ_TYPE));
    uint8_t index_5 = 0u;
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 4u) == 0u) {
        if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 8u) == 0u) {
            uint8_t value = 0u;
            if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 1u) == 0u) {
                if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 2u) == 0u) {
                    update_menu_highlight(g);
                    return;
                }
            } else if ((ram8(g, WRAM_SUB_TANKS) & 0x80u) != 0u) {
                set_obj8(g, OBJ_WEAKNESS, obj8(g, OBJ_TYPE));
                set_a8(g, 0x30u);
                draw_sub_tank_title(g);
                set_obj8(g, OBJ_TYPE, 0x16u);
                light_chosen_sub_tank(g);
                value = 2u;
                set_obj8(g, OBJ_SUB_STATE, value);
                set_obj8(g, OBJ_STEP, 0u);
                dim_last_weapon(g);
                play_sound_centred(g, 0x1Cu);
                update_menu_highlight(g);
                return;
            }
            set_obj8(g, OBJ_WEAKNESS, obj8(g, OBJ_TYPE));
            set_obj8(g, OBJ_TYPE, 0x1Eu);
            light_exit(g);
            value = 4u;
            set_obj8(g, OBJ_SUB_STATE, value);
            set_obj8(g, OBJ_STEP, 0u);
            dim_last_weapon(g);
            play_sound_centred(g, 0x1Cu);
        } else {
            uint8_t index_3 = obj8(g, OBJ_TYPE);
            uint8_t index_4 = 0u;
            for (;;) {
                if (((uint8_t)(index_3 - 2u) & 0x80u) == 0u) {
                    index_4 = index_3 - 2u;
                } else {
                    index_4 = 0x14u;
                }
                if (index_4 == obj8(g, OBJ_TYPE)) {
                    break;
                }
                if (index_4 == 0u) {
                    index_5 = index_4;
                } else {
                    if ((ram8(g, WRAM_SUB_TANKS + 3u + index_4) & 0x40u) == 0u) {
                        index_3 = index_4;
                        continue;
                    }
                    index_5 = index_4;
                }
                set_obj8(g, OBJ_TYPE, index_5);
                set_a8(g, index_5);
                load_palette_of_weapon_long(g);
                dim_last_weapon(g);
                light_chosen_weapon(g);
                play_sound_centred(g, 0x1Cu);
                break;
            }
        }
        update_menu_highlight(g);
        return;
    }
    uint8_t index = obj8(g, OBJ_TYPE);
    bool leaving = false;
    uint8_t index_2 = 0u;
    for (;;) {
        if ((uint8_t)(index + 2u) != 0x16u) {
            index_2 = index + 2u;
        } else {
            index_2 = 0u;
        }
        if (index_2 == obj8(g, OBJ_TYPE)) {
            break;
        }
        if (index_2 == 0u) {
            index_5 = index_2;
            leaving = true;
            break;
        }
        if ((ram8(g, WRAM_SUB_TANKS + 3u + index_2) & 0x40u) == 0u) {
            index = index_2;
            continue;
        }
        index_5 = index_2;
        leaving = true;
        break;
    }
    if (!leaving) {
        update_menu_highlight(g);
        return;
    }
    set_obj8(g, OBJ_TYPE, index_5);
    set_a8(g, index_5);
    load_palette_of_weapon_long(g);
    dim_last_weapon(g);
    light_chosen_weapon(g);
    play_sound_centred(g, 0x1Cu);
    update_menu_highlight(g);
}

ROUTINE(dim_last_weapon) {
    set_a8(g, obj8(g, 0x36u));
    dim_weapon(g);
}

ROUTINE(dim_weapon) {
    uint8_t index = 0u;
    if (((uint8_t)g->a >> 1) != 0u) {
        index = ram8(g, WRAM_SUB_TANKS + 3u + (uint8_t)g->a) & 0x1Fu;
    } else {
        index = 0x1Cu;
    }
    uint8_t value = rom8(g, DIM_WEAPON_DATA + ((uint8_t)g->a >> 1));
    set_a8(g, 0x3Cu);
    g->x = value;
    g->y = index;
    queue_energy_bar(g);
    set_a8(g, 0x3Cu);
    queue_menu_name(g);
    set_a8(g, 0x34u);
    queue_menu_icon(g);
}

ROUTINE(light_chosen_weapon) {
    set_a8(g, obj8(g, OBJ_TYPE));
    light_weapon(g);
}

ROUTINE(light_weapon) {
    uint8_t index = 0u;
    if (((uint8_t)g->a >> 1) != 0u) {
        index = ram8(g, WRAM_SUB_TANKS + 3u + (uint8_t)g->a) & 0x1Fu;
    } else {
        index = 0x1Cu;
    }
    uint8_t value = rom8(g, DIM_WEAPON_DATA + ((uint8_t)g->a >> 1));
    set_a8(g, 0x30u);
    g->x = value;
    g->y = index;
    queue_energy_bar(g);
    set_a8(g, 0x30u);
    queue_menu_name(g);
    set_a8(g, 0x28u);
    queue_menu_icon(g);
}

ROUTINE(pause_menu_sub_tanks) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: pause_menu_pick_sub_tank(g); break;
    case 2u: pause_menu_use_sub_tank(g); break;
    default: break;
    }
    update_menu_highlight(g);
}

ROUTINE(pause_menu_pick_sub_tank) {
    set_obj8(g, 0x36u, obj8(g, OBJ_TYPE));
    uint8_t value_6 = (uint8_t)(obj8(g, OBJ_TYPE) - 0x16u) >> 1;
    uint8_t index = 0u;
    uint8_t value = 0u;
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x0Cu) == 0u) {
        if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 2u) == 0u) {
            if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 1u) == 0u) {
                if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x40u) != 0u && ram8(g, WRAM_PLAYER_CHARACTER) == 0u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != ram8(g, WRAM_MAX_HEALTH)) {
                    set_obj8(g, OBJ_WALL_TILE, 0u);
                    uint8_t value_4 = ram8(g, WRAM_SUB_TANKS + value_6) & 0x1Fu;
                    if (value_4 != 0u) {
                        set_obj8(g, OBJ_CONTACT, value_6);
                        uint8_t value_2 = 0u;
                        if (value_4 != 0x0Eu) {
                            value_2 = value_4;
                        } else {
                            add_obj8(g, OBJ_WALL_TILE, 1);
                            uint8_t value_3 = value_4 << 1;
                            value_2 = value_3;
                        }
                        set_obj8(g, OBJ_TERRAIN_TOUCH, value_2);
                        set_obj8(g, OBJ_PROBE_Y, 2u);
                        set_obj8(g, 0x34u, 2u);
                        set_obj8(g, OBJ_STEP, 2u);
                    }
                }
                return;
            }
            uint8_t value_7 = value_6 + 1u;
            if ((value_7 & 1u) != 0u) {
                index = value_7;
                if ((ram8(g, WRAM_SUB_TANKS + index) & 0x80u) != 0u) {
                    set_obj8(g, OBJ_TYPE, (index << 1) + 0x16u);
                    dim_last_sub_tank(g);
                    light_chosen_sub_tank(g);
                    play_sound_centred(g, 0x1Cu);
                    return;
                }
            }
            set_obj8(g, OBJ_TYPE, 0x1Eu);
            light_exit(g);
            value = 4u;
        } else {
            uint8_t value_5 = value_6 - 1u;
            if ((value_5 & 1u) == 0u) {
                index = value_5;
                if ((ram8(g, WRAM_SUB_TANKS + index) & 0x80u) != 0u) {
                    set_obj8(g, OBJ_TYPE, (index << 1) + 0x16u);
                    dim_last_sub_tank(g);
                    light_chosen_sub_tank(g);
                    play_sound_centred(g, 0x1Cu);
                    return;
                }
                set_obj8(g, OBJ_TYPE, 0x1Eu);
                light_exit(g);
                value = 4u;
            } else {
                set_obj8(g, OBJ_TYPE, obj8(g, OBJ_WEAKNESS));
                light_chosen_weapon(g);
                value = 0u;
            }
        }
        set_obj8(g, OBJ_SUB_STATE, value);
        set_obj8(g, OBJ_STEP, 0u);
        dim_last_sub_tank(g);
        set_a8(g, 0x3Cu);
        draw_sub_tank_title(g);
        play_sound_centred(g, 0x1Cu);
        return;
    }
    index = value_6 ^ 2u;
    if ((ram8(g, WRAM_SUB_TANKS + index) & 0x80u) == 0u) {
        set_obj8(g, OBJ_TYPE, 0x1Eu);
        light_exit(g);
        value = 4u;
        set_obj8(g, OBJ_SUB_STATE, value);
        set_obj8(g, OBJ_STEP, 0u);
        dim_last_sub_tank(g);
        set_a8(g, 0x3Cu);
        draw_sub_tank_title(g);
    } else {
        set_obj8(g, OBJ_TYPE, (index << 1) + 0x16u);
        dim_last_sub_tank(g);
        light_chosen_sub_tank(g);
    }
    play_sound_centred(g, 0x1Cu);
}

ROUTINE(dim_last_sub_tank) {
    set_a8(g, obj8(g, 0x36u));
    dim_sub_tank(g);
}

ROUTINE(dim_sub_tank) {
    uint8_t value = (uint8_t)((uint8_t)g->a - 0x16u) >> 1;
    uint8_t value_2 = ram8(g, WRAM_SUB_TANKS + value) & 0x0Fu;
    uint8_t index = 0u;
    if (value_2 < 0x0Fu) {
        index = value_2;
    } else {
        index = 0x0Eu;
    }
    set_a8(g, 0x38u);
    g->x = value;
    g->y = index;
    draw_sub_tank(g);
}

ROUTINE(light_chosen_sub_tank) {
    set_a8(g, obj8(g, OBJ_TYPE));
    light_sub_tank(g);
}

ROUTINE(light_sub_tank) {
    uint8_t value = (uint8_t)((uint8_t)g->a - 0x16u) >> 1;
    uint8_t value_2 = ram8(g, WRAM_SUB_TANKS + value) & 0x0Fu;
    uint8_t index = 0u;
    if (value_2 < 0x0Fu) {
        index = value_2;
    } else {
        index = 0x0Eu;
    }
    set_a8(g, 0x2Cu);
    g->x = value;
    g->y = index;
    draw_sub_tank(g);
}

ROUTINE(pause_menu_use_sub_tank) {
    add_obj8(g, OBJ_PROBE_Y, -1);
    if (obj8(g, OBJ_PROBE_Y) == 0u) {
        set_obj8(g, OBJ_PROBE_Y, 2u);
        play_sound_centred(g, 0x15u);
        if (ram8(g, WRAM_PLAYER_HEALTH) != ram8(g, WRAM_MAX_HEALTH)) {
            add_ram8(g, WRAM_PLAYER_HEALTH, 1);
        }
        add_obj8(g, OBJ_TERRAIN_TOUCH, -1);
        if (obj8(g, OBJ_WALL_TILE) == 0u || (obj8(g, OBJ_TERRAIN_TOUCH) & 1u) != 0u) {
            add_ram8(g, WRAM_SUB_TANKS + obj8(g, OBJ_CONTACT), -1);
        }
        if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
            level_sub_tanks(g);
            set_obj8(g, 0x34u, 0u);
            set_obj8(g, OBJ_STEP, 0u);
        }
    }
    set_a8(g, 0x30u);
    draw_pause_health(g);
    draw_sub_tanks(g);
}

ROUTINE(pause_menu_exit) {
    uint8_t value = 0u;
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 1u) == 0u) {
        if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 2u) != 0u) {
            if ((ram8(g, WRAM_SUB_TANKS) & 0x80u) == 0u) {
                set_obj8(g, OBJ_TYPE, obj8(g, OBJ_WEAKNESS));
                light_chosen_weapon(g);
                value = 0u;
            } else {
                set_obj8(g, OBJ_TYPE, 0x16u);
                light_chosen_sub_tank(g);
                set_a8(g, 0x30u);
                draw_sub_tank_title(g);
                value = 2u;
            }
            set_obj8(g, OBJ_SUB_STATE, value);
            set_obj8(g, OBJ_STEP, 0u);
            dim_exit(g);
            play_sound_centred(g, 0x1Cu);
        }
        update_menu_highlight(g);
        return;
    }
    set_obj8(g, OBJ_TYPE, obj8(g, OBJ_WEAKNESS));
    light_chosen_weapon(g);
    value = 0u;
    set_obj8(g, OBJ_SUB_STATE, value);
    set_obj8(g, OBJ_STEP, 0u);
    dim_exit(g);
    play_sound_centred(g, 0x1Cu);
    update_menu_highlight(g);
}

ROUTINE(dim_exit) {
    set_a8(g, 0x3Cu);
    g->x = 0x0016u;
    queue_menu_name(g);
    set_a8(g, 0x34u);
    queue_menu_icon(g);
}

ROUTINE(light_exit) {
    set_a8(g, 0x30u);
    g->x = 0x0016u;
    queue_menu_name(g);
    set_a8(g, 0x28u);
    queue_menu_icon(g);
}

ROUTINE(pause_menu_slide_to_call) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        dim_menu_item(g);
    }
    uint16_t value = 0u;
    if (((uint16_t)(ram16(g, WRAM_BG1_X) + 0x0070u) & 0x8000u) == 0u) {
        value = ram16(g, WRAM_BG1_X) - 3u;
    } else {
        set_obj8(g, 0x38u, 2u);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, OBJ_STEP, 0u);
        set_obj8(g, 0x34u, 0u);
        value = 0xFF8Du;
    }
    set_ram16(g, WRAM_BG1_X, value);
    update_menu_highlight(g);
}

ROUTINE(pause_menu_slide_back) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, 0x38u, 0u);
    }
    uint16_t value = 0u;
    if (((uint16_t)(ram16(g, WRAM_BG1_X) + 3u) & 0x8000u) != 0u) {
        value = ram16(g, WRAM_BG1_X) + 3u;
    } else {
        set_obj16(g, OBJ_SUB_STATE, obj16(g, 0x37u));
        light_menu_item(g);
        set_obj8(g, 0x34u, 0u);
        value = 0u;
    }
    set_ram16(g, WRAM_BG1_X, value);
    update_menu_highlight(g);
}

ROUTINE(pause_menu_call_choose) {
    if ((ram8(g, WRAM_PLAYER_PAD_PRESSED + 1u) & 0x10u) != 0u && obj8(g, 0x39u) != 4u) {
        play_sound_centred(g, 0x1Du);
        set_ram8(g, WRAM_MESSAGE_FLAGS, ram8(g, WRAM_MESSAGE_FLAGS) | 0x40u);
        set_a8(g, (ram8(g, WRAM_PLAYER_CHARACTER) >> 1) + 0x2Du);
        start_message(g);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_PLAYER_PAD_HELD, 0u);
        set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, 0u);
        uint16_t own_page = g->dp;
        g->dp = 0x1898u;
        start_anim(g, obj8(g, OBJ_PARAM) + 2u);
        g->dp = own_page;
    }
    update_menu_highlight(g);
}

ROUTINE(pause_menu_call_forced) {
    add_obj8(g, 0x3Du, -1);
    if (obj8(g, 0x3Du) == 0u) {
        set_ram8(g, WRAM_MESSAGE_FLAGS, ram8(g, WRAM_MESSAGE_FLAGS) | 0x40u);
        set_a8(g, 0x2Fu);
        start_message(g);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_ram8(g, WRAM_PLAYER_PAD_HELD, 0u);
        set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, 0u);
        uint16_t own_page = g->dp;
        g->dp = 0x1898u;
        start_anim(g, obj8(g, OBJ_PARAM) + 2u);
        g->dp = own_page;
    }
    update_menu_highlight(g);
}

ROUTINE(pause_menu_call_wait_text) {
    set_ram8(g, WRAM_PLAYER_PAD_HELD, 0u);
    set_ram8(g, WRAM_PLAYER_PAD_HELD + 1u, 0u);
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        set_obj8(g, 0x3Du, 0x3Cu);
        uint16_t own_page = g->dp;
        g->dp = 0x1898u;
        start_anim(g, obj8(g, OBJ_PARAM));
        g->dp = own_page;
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
    update_menu_highlight(g);
}

ROUTINE(pause_menu_call_switch) {
    add_obj8(g, 0x3Du, -1);
    if (obj8(g, 0x3Du) == 0u) {
        set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) ^ 2u);
        set_obj8(g, OBJ_TYPE, 0u);
        set_ram8(g, WRAM_PLAYER_SUB_STATE, 0x76u);
        set_ram8(g, WRAM_PLAYER_STEP, 0u);
        set_ram8(g, WRAM_PLAYER_FORCED_STATE, 0u);
        set_obj8(g, OBJ_STATE, 4u);
    }
    update_menu_highlight(g);
}

ROUTINE(light_menu_item) {
    set_a8(g, obj8(g, OBJ_TYPE));
    switch (obj8(g, OBJ_TYPE)) {
    case 0u:
    case 2u:
    case 4u:
    case 6u:
    case 8u:
    case 0x0Au:
    case 0x0Cu:
    case 0x0Eu:
    case 0x10u:
    case 0x12u:
    case 0x14u: light_weapon(g); break;
    case 0x16u:
    case 0x18u:
    case 0x1Au:
    case 0x1Cu: light_sub_tank(g); break;
    case 0x1Eu: light_exit(g); break;
    default: break;
    }
}

ROUTINE(dim_menu_item) {
    set_a8(g, obj8(g, OBJ_TYPE));
    switch (obj8(g, OBJ_TYPE)) {
    case 0u:
    case 2u:
    case 4u:
    case 6u:
    case 8u:
    case 0x0Au:
    case 0x0Cu:
    case 0x0Eu:
    case 0x10u:
    case 0x12u:
    case 0x14u: dim_weapon(g); break;
    case 0x16u:
    case 0x18u:
    case 0x1Au:
    case 0x1Cu: dim_sub_tank(g); break;
    case 0x1Eu: dim_exit(g); break;
    default: break;
    }
}

ROUTINE(pause_menu_close) {
    set_a8(g, 0xFEu);
    g->y = 0x00FFu;
    sound_queue_long(g);
    if (obj8(g, OBJ_HEALTH) == 0u) {
        uint16_t own_page = g->dp;
        g->dp = 0u;
        g->x = 1u;
        g->y = 2u;
        fade_out_step(g);
        g->dp = own_page;
    } else {
        uint16_t own_page_3 = g->dp;
        g->dp = 0u;
        fade_out(g);
        g->dp = own_page_3;
    }
    set_ram16(g, WRAM_CAMERA_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_BG1_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_CAMERA_Y, obj16(g, OBJ_Y));
    set_ram16(g, WRAM_BG1_Y, obj16(g, OBJ_Y));
    set_ram16(g, WRAM_BG2_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, WRAM_BG2_Y, ram16(g, WRAM_BACK_LAYER_Y));
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, obj8(g, 0x3Au));
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 0u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 0u);
    restore_stage_graphics(g);
    set_ram8(g, WRAM_MAIN_LAYERS, obj8(g, 0x3Cu));
    set_ram8(g, WRAM_BG3_MAP, obj8(g, 0x3Eu));
    set_ram8(g, WRAM_PAUSE_REQUEST, obj8(g, OBJ_HEALTH) | 0x80u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    load_hdma(g);
    load_display(g);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x1818u, 0x7F0000u + 0xC840u, 0x00E0u);
    g->db = 0u;
    g->db = own_bank;
    set_ram16(g, WRAM_BG3_Y, obj16(g, OBJ_INVULNERABLE));
    set_ram16(g, WRAM_BG3_X, obj16(g, OBJ_TILE_SET + 1u));
    apply_menu_weapon(g);
    set_ram8(g, WRAM_PALETTE_DIRTY, ram8(g, WRAM_PALETTE_DIRTY) | 1u);
    set_ram8(g, WRAM_SCENE_VARS + 10u, ram8(g, WRAM_SCENE_VARS + 10u) & 0xBFu);
    uint16_t own_page_2 = g->dp;
    g->dp = 0u;
    draw_all_sprites(g);
    g->dp = own_page_2;
}

ROUTINE(load_pause_graphics) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    reg_write8(g, INIDISP, 0x80u);
    set_ram8(g, WRAM_BRIGHTNESS, 0x80u);
    save_back_tilemap(g);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 7u);
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    task_yield(g);
    g->y = 0x007Cu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0084u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x007Eu;
    load_graphics_set(g);
    task_yield(g);
    uint8_t index = 0u;
    uint16_t value = 0u;
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x2Cu && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x76u && ram8(g, WRAM_STAGE) != 0u && ram8(g, WRAM_STAGE) != 9u && ram8(g, WRAM_STAGE) != 0x0Cu && ram8(g, WRAM_STAGE) != 0x0Du && (ram8(g, WRAM_SCENE_VARS + 10u) & 0x80u) == 0u) {
        if ((ram8(g, WRAM_PLAYER_CHARACTER) & 2u) != 0u) {
            set_ram8(g, WRAM_PAUSE_CALL_KIND, 2u);
            index = 0x92u;
        } else if ((ram8(g, WRAM_STAGE_FLAGS) & 1u) == 0u && (ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) == 0u) {
            set_ram8(g, WRAM_PAUSE_CALL_KIND, 0u);
            index = 0x94u;
        } else {
            set_ram8(g, WRAM_PAUSE_CALL_KIND, 4u);
            index = 0x96u;
        }
        g->y = index;
        load_graphics_set(g);
        task_yield(g);
        if (ram8(g, WRAM_STAGE) != 0x0Eu) {
            value = ram8(g, WRAM_STAGE);
        } else {
            value = 0x000Bu;
        }
        set_ram16(g, 0x10u, rom16(g, LOAD_GRAPHICS_SET_DATA + (uint8_t)(((value << 1) + 4u) + (((value & 0x8000u) != 0u) ? 1u : 0u))));
        set_ram8(g, 0x0098u, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u)));
        set_ram16(g, 0x00F9u, 0u);
        start_unpack_graphics(g);
        g->y = 0x00F8u;
        load_palette_set(g);
        set_ram16(g, WRAM_PALETTE, ram16(g, 0x0324u));
        load_weapon_palette_long(g);
        g->y = 0u;
        load_palette_set(g);
        g->y = 0x0092u;
        queue_uploads(g);
        task_yield(g);
        reg_write8(g, INIDISP, 0x80u);
        nmi_off(g);
        reg_write8(g, HDMAEN, 0u);
        draw_weapon_energy(g);
        draw_weapon_names(g);
        draw_lives(g);
        draw_exit_name(g);
        draw_ride_armour_icons(g);
        nmi_on(g);
        draw_sub_tanks(g);
        task_yield(g);
        set_a8(g, 0x30u);
        draw_pause_health(g);
        task_yield(g);
        set_a8(g, 0x3Cu);
        draw_sub_tank_title(g);
        task_yield(g);
        g->dp = own_page;
        return;
    }
    set_ram8(g, WRAM_PAUSE_CALL_KIND, 4u);
    index = 0x96u;
    g->y = index;
    load_graphics_set(g);
    task_yield(g);
    if (ram8(g, WRAM_STAGE) != 0x0Eu) {
        value = ram8(g, WRAM_STAGE);
    } else {
        value = 0x000Bu;
    }
    set_ram16(g, 0x10u, rom16(g, LOAD_GRAPHICS_SET_DATA + (uint8_t)(((value << 1) + 4u) + (((value & 0x8000u) != 0u) ? 1u : 0u))));
    set_ram8(g, 0x0098u, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u)));
    set_ram16(g, 0x00F9u, 0u);
    start_unpack_graphics(g);
    g->y = 0x00F8u;
    load_palette_set(g);
    set_ram16(g, WRAM_PALETTE, ram16(g, 0x0324u));
    load_weapon_palette_long(g);
    g->y = 0u;
    load_palette_set(g);
    g->y = 0x0092u;
    queue_uploads(g);
    task_yield(g);
    reg_write8(g, INIDISP, 0x80u);
    nmi_off(g);
    reg_write8(g, HDMAEN, 0u);
    draw_weapon_energy(g);
    draw_weapon_names(g);
    draw_lives(g);
    draw_exit_name(g);
    draw_ride_armour_icons(g);
    nmi_on(g);
    draw_sub_tanks(g);
    task_yield(g);
    set_a8(g, 0x30u);
    draw_pause_health(g);
    task_yield(g);
    set_a8(g, 0x3Cu);
    draw_sub_tank_title(g);
    task_yield(g);
    g->dp = own_page;
}

ROUTINE(restore_stage_graphics) {
    uint16_t own_page = g->dp;
    uint8_t own_bank_2 = g->db;
    g->dp = 0u;
    reg_write8(g, INIDISP, 0x80u);
    load_back_tilemap(g);
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    task_yield(g);
    draw_front_screen(g);
    do {
        task_yield(g);
    } while (ram8(g, WRAM_DRAW_COUNTS + 13u) != 0u);
    g->y = 0u;
    queue_uploads(g);
    task_yield(g);
    g->y = (uint8_t)((ram8(g, WRAM_STAGE) << 1) + 0x60u);
    load_palette_set(g);
    start_load_section_sprites(g);
    do {
        task_yield(g);
    } while (ram8(g, WRAM_GAME_SUB_STEP + 6u) != 0u);
    start_load_section_tiles(g);
    do {
        task_yield(g);
    } while (ram8(g, 0x0050u) != 0u);
    g->y = 0x005Au;
    load_graphics_set(g);
    set_a8(g, 0x10u);
    task_wait(g);
    uint8_t own_bank = 0u;
    if (ram8(g, WRAM_MESSAGE_FLAGS + 2u) != 0u) {
        if (ram8(g, WRAM_MESSAGE_FLAGS + 2u) == 0xFFu) {
            g->y = 0x00A2u;
            queue_uploads(g);
            g->y = 0x00A4u;
            queue_uploads(g);
            if (ram8(g, WRAM_MESSAGE_FLAGS + 3u) != 0u) {
                g->y = ram8(g, WRAM_MESSAGE_FLAGS + 3u);
                load_graphics_set(g);
                task_yield(g);
            }
            if ((ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 4u) != 0u) {
                reg_write8(g, BG1SC, (ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 3u) | 0x50u);
            }
            if ((ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 0x20u) != 0u) {
                reg_write8(g, BG2SC, ((ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 0x18u) >> 3) | 0x58u);
            }
            own_bank = g->db;
            copy_bytes(g, 0x000000u + 0x0300u, 0x7F0000u + 0xBC00u, 0x0200u);
            g->db = 0u;
            g->db = own_bank;
            g->x = 0x0010u;
            g->y = (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x40u);
            load_palette_set_at(g);
            g->x = 0x0020u;
            g->y = 0x001Cu;
            load_palette_set_at(g);
            g->y = 0x00A0u;
            load_palette_set(g);
            g->dp = own_page;
            g->db = own_bank_2;
            return;
        }
        g->y = ram8(g, WRAM_MESSAGE_FLAGS + 2u);
        load_graphics_set(g);
        task_yield(g);
    }
    if ((ram8(g, WRAM_STAGE) != 0u || ram8(g, WRAM_CHECKPOINT) != 2u) && rom8(g, LOAD_STAGE_DATA_2 + ram8(g, WRAM_STAGE)) != 0u) {
        g->y = rom8(g, LOAD_STAGE_DATA_2 + ram8(g, WRAM_STAGE));
        load_graphics_set(g);
        task_yield(g);
    }
    if (ram8(g, WRAM_MESSAGE_FLAGS + 3u) != 0u) {
        g->y = ram8(g, WRAM_MESSAGE_FLAGS + 3u);
        load_graphics_set(g);
        task_yield(g);
    }
    if ((ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 4u) != 0u) {
        reg_write8(g, BG1SC, (ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 3u) | 0x50u);
    }
    if ((ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 0x20u) != 0u) {
        reg_write8(g, BG2SC, ((ram8(g, WRAM_TILEMAP_BASE_OVERRIDE) & 0x18u) >> 3) | 0x58u);
    }
    own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x0300u, 0x7F0000u + 0xBC00u, 0x0200u);
    g->db = 0u;
    g->db = own_bank;
    g->x = 0x0010u;
    g->y = (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x40u);
    load_palette_set_at(g);
    g->x = 0x0020u;
    g->y = 0x001Cu;
    load_palette_set_at(g);
    g->y = 0x00A0u;
    load_palette_set(g);
    g->dp = own_page;
    g->db = own_bank_2;
}

static void draw_armour_part_at(Game *g, uint16_t page, uint8_t number) {
    g->dp = page;
    set_obj8(g, OBJ_PARAM, number);
    draw_pause_armour_part(g);
}

static uint8_t portrait_anim(const Game *g) {
    uint8_t kind = ram8(g, WRAM_PAUSE_CALL_KIND);
    if (kind == 0u || kind == 4u) {
        return 0u;
    }
    switch (ram8(g, WRAM_ARMOUR) & 5u) {
    case 1u: return 4u;
    case 4u: return 8u;
    case 5u: return 0x0Cu;
    default: return 0u;
    }
}

static void draw_call_and_frame(Game *g) {
    g->dp = PORTRAIT_PAGE;
    set_obj8(g, OBJ_PARAM, portrait_anim(g));
    draw_pause_call_portrait(g);
    g->dp = FRAME_PAGE;
    if (obj8(g, MODE) == 0u) {
        set_obj8(g, OBJ_ATTR, 0x20u);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_SPRITE_SET, 0x11u);
        start_anim(g, 0u);
        set_obj16(g, OBJ_X, 0x009Cu);
        set_obj16(g, OBJ_Y, 0x002Fu);
    }
    draw_on_screen(g);
}

static void draw_x_parts(Game *g) {
    uint8_t armour = ram8(g, WRAM_ARMOUR);
    if ((armour & 8u) != 0u) {
        draw_armour_part_at(g, LEG_PAGE, 4u);
    }
    if ((armour & 4u) != 0u) {
        draw_armour_part_at(g, BODY_PAGE, 3u);
    }
    if ((armour & 2u) != 0u) {
        draw_armour_part_at(g, ARM_PAGE, 2u);
    }
    draw_armour_part_at(g, HELMET_PAGE, armour & 1u);
}

ROUTINE(draw_pause_parts) {
    uint16_t page = g->dp;
    switch (ram8(g, WRAM_PLAYER_CHARACTER)) {
    case 0u:
        draw_x_parts(g);
        draw_call_and_frame(g);
        break;
    case 2u:
        draw_armour_part_at(g, HELMET_PAGE, 5u);
        draw_call_and_frame(g);
        break;
    default: break;
    }
    g->dp = page;
}

ROUTINE(draw_pause_armour_part) {
    if (obj8(g, MODE) == 0u) {
        set_obj8(g, 0x06u, 0u);
        set_obj8(g, 0x09u, 0u);
        set_obj8(g, 0x05u, 0xD0u);
        set_obj8(g, 0x08u, 0x31u);
        g->x = obj8(g, 0x0Bu);
        set_obj8(g, 0x16u, rom8(g, DRAW_PAUSE_ARMOUR_PART_DATA + g->x));
        set_obj8(g, 0x11u, 0x22u);
        set_obj8(g, 0x12u, 0u);
        set_obj8(g, 0x18u, 0xB0u);
        set_obj8(g, MODE, (uint8_t)(obj8(g, MODE) + 1u));
        set_a8(g, 0x50u);
        set_anim(g);
    }
    draw_on_screen(g);
}

ROUTINE(draw_pause_call_portrait) {
    if (obj8(g, OBJ_STATE) == 0u) {
        set_obj8(g, OBJ_SPRITE_SET, rom8(g, DRAW_PAUSE_CALL_PORTRAIT_DATA + (ram8(g, WRAM_PAUSE_CALL_KIND) >> 1)));
        g->a = rom16(g, DRAW_PAUSE_CALL_PORTRAIT_DATA_2 + ram8(g, WRAM_PAUSE_CALL_KIND));
        g->x = 0x0020u;
        g->y = rom16(g, DRAW_PAUSE_CALL_PORTRAIT_DATA_2 + ram8(g, WRAM_PAUSE_CALL_KIND));
        load_palette_set_at(g);
        set_obj8(g, OBJ_ATTR, 0x24u);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_TILE_BASE, 0x80u);
        set_obj8(g, OBJ_X + 1u, 0u);
        set_obj8(g, OBJ_Y + 1u, 0u);
        set_obj8(g, OBJ_X, 0x44u);
        set_obj8(g, OBJ_Y, 0x38u);
        add_obj8(g, OBJ_STATE, 1);
        start_anim(g, obj8(g, OBJ_PARAM));
    }
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(level_sub_tanks) {
    uint8_t at;
    uint8_t total;
    set_ram8(g, 0x0000u, 0u);
    for (at = 0u; at < 4u; at++) {
        uint8_t tank = ram8(g, WRAM_SUB_TANKS + at);
        if ((tank & 0x80u) == 0u) {
            break;
        }
        set_ram8(g, 0x0000u, (uint8_t)((tank & 0x1Fu) + ram8(g, 0x0000u)));
    }
    for (at = 0u; at < 4u; at++) {
        set_ram8(g, WRAM_SUB_TANKS + at, ram8(g, WRAM_SUB_TANKS + at) & 0x80u);
    }
    at = 0u;
    for (;;) {
        total = ram8(g, 0x0000u);
        set_a8(g, total);
        if (total == 0u) {
            break;
        }
        if (total < 0x0Eu) {
            set_a8(g, total | 0x80u);
            set_ram8(g, WRAM_SUB_TANKS + at, (uint8_t)g->a);
            break;
        }
        set_ram8(g, 0x0000u, (uint8_t)(total - 0x0Eu));
        set_a8(g, 0x8Eu);
        set_ram8(g, WRAM_SUB_TANKS + at, 0x8Eu);
        at++;
    }
    g->x = at;
}

ROUTINE(check_exit_allowed) {
    uint8_t stage = ram8(g, WRAM_STAGE);
    g->x = stage;
    if (stage != 0u && stage < 9u) {
        bool last = false;
        if (stage == 5u) {
            set_a8(g, ram8(g, WRAM_FINAL_STAGE));
            last = (uint8_t)g->a == 4u;
        }
        if (!last) {
            g->x = rom8(g, STAGE_WEAPON_OFFSETS + g->x);
            set_a8(g, ram8(g, WRAM_WEAPON_ENERGY + g->x) & 0x40u);
            if ((uint8_t)g->a != 0u) {
                g->z = false;
                return;
            }
        }
    }
    menu_sound(g, 0x5Au);
    set_a8(g, 0u);
    g->z = true;
}

ROUTINE(start_menu_highlight) {
    g->a = 0xC640u;
    build_menu_highlight(g);
    g->a = 0xC740u;
    build_menu_highlight(g);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(update_menu_highlight) {
    if (obj16(g, OBJ_FLOOR_TILE) != 0u) {
        uint8_t own_bank = g->db;
        copy_bytes(g, 0x000000u + 0x0952u, 0x7F0000u + 0xC740u, 0x000Du);
        g->db = 0u;
        g->db = own_bank;
        g->a = 0xC640u;
        build_menu_highlight(g);
    } else {
        uint8_t own_bank_2 = g->db;
        copy_bytes(g, 0x000000u + 0x0952u, 0x7F0000u + 0xC640u, 0x000Du);
        g->db = 0u;
        g->db = own_bank_2;
        g->a = 0xC740u;
        build_menu_highlight(g);
    }
    set_obj8(g, OBJ_FLOOR_TILE, obj8(g, OBJ_FLOOR_TILE) ^ 1u);
}

ROUTINE(build_menu_highlight) {
    uint16_t page = g->dp;
    int at;
    set_ram16(g, 0x0014u, g->a);
    set_ram16(g, 0x0000u, obj16(g, SELECTED) & 0xFFu);
    g->dp = 0u;
    g->x = obj16(g, 0x00u);
    set_obj16(g, 0x10u, rom16(g, BUILD_MENU_HIGHLIGHT_DATA + g->x));
    set_obj16(g, 0x16u, 0x007Fu);
    for (at = 0x0Fu; at >= 0; at--) {
        g->a = mem16(g, ROM_BANK + (uint32_t)obj16(g, 0x10u) + (uint32_t)at);
        set_ram16(g, 0x10000u + (uint16_t)(obj16(g, 0x14u) + at), g->a);
    }
    g->y = 0xFFFFu;
    g->dp = page;
}

ROUTINE(save_hdma) {
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    unsigned i;
    copy_ram(g, SAVED_HDMA, 0x08D1u, 0x31u);
    copy_ram(g, SAVED_HDMA_TABLE, 0x0952u, 0x50u);
    for (i = 0u; i < 7u; i++) {
        set_ram16(g, WRAM_HDMA_CHANNELS + i * 7u, 0u);
    }
    reg_write8(g, HDMAEN_ADDRESS, 0u);
    set_a8(g, 0x4Fu);
    g->a = 0xFFFFu;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(load_hdma) {
    copy_ram(g, 0x08D1u, SAVED_HDMA, 0x31u);
    copy_ram(g, 0x0952u, SAVED_HDMA_TABLE, 0x50u);
    g->a = 0xFFFFu;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
}

ROUTINE(save_display) {
    set_obj8(g, OBJ_ANIM_STEP, ram8(g, WRAM_BRIGHTNESS));
    set_obj8(g, OBJ_ANIM_STEP + 1u, ram8(g, WRAM_MAIN_LAYERS));
    set_obj8(g, OBJ_SPRITE_SET, ram8(g, WRAM_SUB_LAYERS));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, ram8(g, WRAM_MOSAIC));
    set_obj8(g, OBJ_ANIM_FLAGS, ram8(g, WRAM_WINDOW_BG12));
    set_obj8(g, OBJ_X_SPEED, ram8(g, WRAM_WINDOW_BG34));
    set_obj8(g, OBJ_X_SPEED + 1u, ram8(g, WRAM_WINDOW_OBJ));
    set_obj8(g, OBJ_Y_SPEED, ram8(g, WRAM_COLOUR_SELECT));
    set_obj8(g, OBJ_Y_SPEED + 1u, ram8(g, WRAM_COLOUR_MATH));
    set_obj8(g, OBJ_Y_ACCEL, ram8(g, WRAM_BG_MODE));
    set_obj8(g, OBJ_X_ACCEL, ram8(g, WRAM_FIXED_RED));
    set_obj8(g, OBJ_HITBOX, ram8(g, WRAM_FIXED_GREEN));
    set_obj8(g, OBJ_HITBOX + 1u, ram8(g, WRAM_FIXED_BLUE));
    set_obj8(g, OBJ_DAMAGE, ram8(g, WRAM_NMI_MODE));
    uint8_t value = 0u;
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 0x40u) == 0u) {
        value = 0x13u;
    } else {
        value = 0x12u;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, value);
    set_ram8(g, WRAM_SUB_LAYERS, 0u);
    set_ram8(g, WRAM_BG_MODE, 9u);
    set_ram8(g, WRAM_FIXED_RED, 0x0Cu);
    set_ram8(g, WRAM_FIXED_GREEN, 0x0Cu);
    set_ram8(g, WRAM_FIXED_BLUE, 0x0Cu);
    set_ram8(g, WRAM_NMI_MODE, 0u);
    reg_write8(g, TMW, 0u);
    reg_write8(g, TSW, 0u);
    set_ram8(g, WRAM_MOSAIC, 0u);
    set_ram8(g, WRAM_WINDOW_BG12, 0u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 0x20u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x10u);
    set_ram8(g, WRAM_COLOUR_MATH, 0x82u);
    reg_write8(g, WH0, 0u);
    reg_write8(g, WH2, 0u);
    reg_write8(g, WH1, 0xFFu);
    reg_write8(g, WH3, 0xFFu);
    reg_write8(g, WBGLOG, 0u);
    reg_write8(g, WOBJLOG, 0u);
    set_obj8(g, OBJ_LAST_X, ram8(g, WRAM_PLAYER_VISIBLE));
    set_obj8(g, OBJ_LAST_X + 1u, ram8(g, 0x0AF6u));
    set_obj8(g, OBJ_LAST_Y, ram8(g, 0x0B16u));
    set_obj8(g, OBJ_LAST_Y + 1u, ram8(g, 0x0B36u));
    set_ram8(g, WRAM_PLAYER_VISIBLE, 0u);
    set_ram8(g, 0x0AF6u, 0u);
    set_ram8(g, 0x0B16u, 0u);
    set_ram8(g, 0x0B36u, 0u);
}

ROUTINE(load_display) {
    unsigned i;
    reg_write8(g, 0x212Eu, ram8(g, WRAM_WINDOW_MAIN));
    reg_write8(g, 0x212Fu, ram8(g, WRAM_WINDOW_SUB));
    reg_write8(g, 0x212Au, ram8(g, 0x1FAAu));
    reg_write8(g, 0x212Bu, ram8(g, 0x1FABu));
    for (i = 0u; i < sizeof KEPT_DISPLAY / sizeof KEPT_DISPLAY[0]; i++) {
        set_a8(g, obj8(g, KEPT_DISPLAY[i].field));
        set_ram8(g, KEPT_DISPLAY[i].ram, (uint8_t)g->a);
    }
}

ROUTINE(draw_weapon_energy) {
    reg_write8(g, VMAIN, 0x80u);
    set_ram8(g, 4u, 0x28u);
    uint8_t value = 0u;
    if (ram8(g, WRAM_PLAYER_WEAPON) != 0u) {
        value = 0x3Cu;
    } else {
        value = 0x30u;
    }
    set_a8(g, value);
    g->x = 0x0014u;
    g->y = 0x001Cu;
    draw_energy_bar(g);
    set_ram8(g, 6u, ram8(g, WRAM_PLAYER_WEAPON) - 2u);
    uint8_t index = 0x12u;
    uint8_t index_2 = 0u;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    do {
        if ((ram8(g, WRAM_WEAPON_ENERGY + index) & 0x40u) != 0u) {
            value_3 = ram8(g, WRAM_WEAPON_ENERGY + index) & 0x1Fu;
            if (value_3 < 0x1Du) {
                index_2 = value_3;
            } else {
                index_2 = 0x1Cu;
            }
            if (index != ram8(g, 6u)) {
                value_2 = 0x3Cu;
            } else {
                value_2 = 0x30u;
            }
            set_a8(g, value_2);
            g->x = index;
            g->y = index_2;
            draw_energy_bar(g);
        }
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
}

ROUTINE(draw_ride_armour_icons) {
    if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 1u) != 0u) {
        g->x = 0u;
        draw_ride_armour_icon(g);
    }
    if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 2u) != 0u) {
        g->x = 2u;
        draw_ride_armour_icon(g);
    }
    if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 4u) != 0u) {
        g->x = 4u;
        draw_ride_armour_icon(g);
    }
    if ((ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 8u) != 0u) {
        g->x = 6u;
        draw_ride_armour_icon(g);
    }
}

ROUTINE(draw_energy_bar) {
    set_ram8(g, 4u, (uint8_t)g->a);
    set_ram8(g, 0u, (uint8_t)g->y);
    reg_write8(g, VMADDL, rom8(g, DRAW_ENERGY_BAR_TILEMAP_QUEUE + g->x));
    reg_write8(g, VMADDH, rom8(g, DRAW_ENERGY_BAR_TILEMAP_QUEUE_2 + g->x));
    reg_write8(g, VMDATAL, 0x10u);
    reg_write8(g, VMDATAH, ram8(g, 4u));
    set_ram8(g, 2u, 7u);
    uint8_t index = ram8(g, 0u);
    uint8_t index_4 = 0u;
    bool leaving = false;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    do {
        uint8_t value = 0x11u;
        uint8_t index_2 = index;
        uint8_t index_3 = 4u;
        leaving = false;
        for (;;) {
            value_3 = index_2 - 1u;
            if ((value_3 & 0x80u) != 0u) {
                value_2 = value;
            } else {
                value = value + 1u;
                index_2 = value_3;
                index_3 = index_3 - 1u;
                if (index_3 != 0u) {
                    continue;
                }
                value_2 = value;
            }
            reg_write8(g, VMDATAL, value_2);
            reg_write8(g, VMDATAH, ram8(g, 4u));
            add_ram8(g, 2u, -1);
            if (ram8(g, 2u) == 0u) {
                leaving = true;
                break;
            }
            if (value_3 != 0xFFu) {
                index = value_3;
                break;
            }
            index_4 = ram8(g, 2u);
            do {
                reg_write8(g, VMDATAL, 0x11u);
                reg_write8(g, VMDATAH, ram8(g, 4u));
                index_4 = index_4 - 1u;
            } while (index_4 != 0u);
            leaving = true;
            break;
        }
    } while (!leaving);
    reg_write8(g, VMDATAL, 0x16u);
    reg_write8(g, VMDATAH, ram8(g, 4u));
}

ROUTINE(draw_weapon_names) {
    reg_write8(g, VMAIN, 0x80u);
    bool flag = false;
    if (ram8(g, WRAM_PLAYER_WEAPON) != 0u) {
        set_a8(g, 0x3Cu);
        g->x = 0x0014u;
        draw_menu_name(g);
        set_a8(g, 0x34u);
        draw_menu_icon(g);
        flag = g->c;
    } else {
        set_a8(g, 0x30u);
        g->x = 0x0014u;
        draw_menu_name(g);
        set_a8(g, 0x28u);
        draw_menu_icon(g);
        flag = g->c;
    }
    set_ram8(g, 6u, ram8(g, WRAM_PLAYER_WEAPON) - 2u);
    bool flag_2 = flag;
    uint8_t index = 0x12u;
    bool flag_3 = false;
    for (;;) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + index) & 0x40u) == 0u) {
            flag_3 = flag_2;
        } else if (index != ram8(g, 6u)) {
            set_a8(g, 0x3Cu);
            g->x = index;
            draw_menu_name(g);
            set_a8(g, 0x34u);
            draw_menu_icon(g);
            flag_3 = g->c;
        } else {
            set_a8(g, 0x30u);
            g->x = index;
            draw_menu_name(g);
            set_a8(g, 0x28u);
            draw_menu_icon(g);
            flag_3 = g->c;
        }
        index = index - 2u;
        if ((index & 0x80u) != 0u) {
            break;
        }
        flag_2 = flag_3;
    }
    g->c = flag_3;
}

ROUTINE(draw_exit_name) {
    reg_write8(g, VMAIN, 0x80u);
    set_a8(g, 0x3Cu);
    g->x = 0x0016u;
    draw_menu_name(g);
    set_a8(g, 0x34u);
    draw_menu_icon(g);
}

ROUTINE(draw_menu_name) {
    set_ram8(g, 2u, (uint8_t)g->a);
    reg_write16(g, VMADDL, rom16(g, DRAW_MENU_NAME_TILEMAP_QUEUE + g->x));
    set_ram16(g, 0x10u, rom16(g, DRAW_MENU_NAME_DATA + g->x));
    uint8_t index = 0u;
    while (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index) != 0u) {
        reg_write8(g, VMDATAL, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index));
        reg_write8(g, VMDATAH, ram8(g, 2u));
        index = index + 1u;
    }
}

ROUTINE(draw_menu_name_unused_return) {
    (void)g;
}

ROUTINE(draw_menu_icon) {
    set_ram8(g, 3u, (uint8_t)g->a);
    set_ram8(g, 2u, 0u);
    reg_write16(g, VMADDL, rom16(g, DRAW_MENU_ICON_TILEMAP_QUEUE + g->x));
    set_ram16(g, 0x10u, rom16(g, DRAW_MENU_ICON_TILEMAP_QUEUE + g->x));
    uint16_t value_2 = rom16(g, DRAW_MENU_ICON_DATA + g->x) | ram16(g, 2u);
    reg_write16(g, VMDATAL, value_2);
    uint16_t value = value_2 + 1u;
    reg_write16(g, VMDATAL, value);
    set_ram16(g, 0u, value);
    reg_write16(g, VMADDL, ram16(g, 0x10u) + 0x0020u);
    reg_write16(g, VMDATAL, ram16(g, 0u) + 0x000Fu);
    reg_write16(g, VMDATAL, ram16(g, 0u) + 0x0010u);
    set_a8(g, ram16(g, 0u) + 0x0010u);
    g->c = ram16(g, 0u) >= 0xFFF1u;
}

ROUTINE(draw_ride_armour_icon) {
    reg_write16(g, VMADDL, rom16(g, DRAW_RIDE_ARMOUR_ICON_DATA + g->x));
    set_ram16(g, 0x10u, rom16(g, DRAW_RIDE_ARMOUR_ICON_DATA + g->x));
    reg_write16(g, VMDATAL, rom16(g, DRAW_RIDE_ARMOUR_ICON_DATA_2 + g->x));
    reg_write16(g, VMDATAL, rom16(g, DRAW_RIDE_ARMOUR_ICON_DATA_2 + g->x) + 1u);
    reg_write16(g, VMADDL, ram16(g, 0x10u) + 0x0020u);
    reg_write16(g, VMDATAL, 0x2C95u);
    reg_write16(g, VMDATAL, 0x2C96u);
}

ROUTINE(queue_energy_bar) {
    set_ram8(g, 4u, (uint8_t)g->a);
    set_ram8(g, 0u, (uint8_t)g->y);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x12u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom8(g, DRAW_ENERGY_BAR_TILEMAP_QUEUE + g->x));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 2u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom8(g, DRAW_ENERGY_BAR_TILEMAP_QUEUE_2 + g->x));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x10u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 4u));
    set_ram8(g, 0x10u, ram8(g, WRAM_TILEMAP_QUEUE_SIZE) + 6u);
    set_ram8(g, 2u, 7u);
    uint8_t index = ram8(g, 0u);
    uint8_t index_4 = 0u;
    bool leaving = false;
    uint8_t value_2 = 0u;
    uint8_t value_3 = 0u;
    do {
        uint8_t value = 0x11u;
        uint8_t index_2 = index;
        uint8_t index_3 = 4u;
        leaving = false;
        for (;;) {
            value_3 = index_2 - 1u;
            if ((value_3 & 0x80u) != 0u) {
                value_2 = value;
            } else {
                value = value + 1u;
                index_2 = value_3;
                index_3 = index_3 - 1u;
                if (index_3 != 0u) {
                    continue;
                }
                value_2 = value;
            }
            set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, 0x10u), value_2);
            set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, 0x10u), ram8(g, 4u));
            add_ram8(g, 0x10u, 1);
            add_ram8(g, 0x10u, 1);
            add_ram8(g, 2u, -1);
            if (ram8(g, 2u) == 0u) {
                leaving = true;
                break;
            }
            if (value_3 != 0xFFu) {
                index = value_3;
                break;
            }
            index_4 = ram8(g, 2u);
            do {
                set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, 0x10u), 0x11u);
                set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, 0x10u), ram8(g, 4u));
                add_ram8(g, 0x10u, 1);
                add_ram8(g, 0x10u, 1);
                index_4 = index_4 - 1u;
            } while (index_4 != 0u);
            leaving = true;
            break;
        }
    } while (!leaving);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, 0x10u), 0x16u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, 0x10u), ram8(g, 4u));
    add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 22);
    g->x = (uint8_t)g->x;
}

ROUTINE(queue_menu_name) {
    set_ram8(g, 1u, (uint8_t)g->a);
    set_ram8(g, 2u, ram8(g, WRAM_TILEMAP_QUEUE_SIZE));
    set_ram8(g, 3u, 0u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom16(g, DRAW_MENU_NAME_TILEMAP_QUEUE + g->x));
    set_ram16(g, 0x10u, rom16(g, DRAW_MENU_NAME_DATA + g->x));
    uint16_t own_page = g->dp;
    g->dp = 0u;
    uint8_t index = ram8(g, WRAM_TILEMAP_QUEUE_SIZE);
    uint8_t index_2 = 0u;
    while (mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_2) != 0u) {
        set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + index, mem8(g, 0x060000u + (uint32_t)ram16(g, 0x10u) + index_2));
        set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + index, ram8(g, 1u));
        add_ram8(g, 3u, 1);
        index = index + 2u;
        index_2 = index_2 + 1u;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, index + 4u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, 2u), ram8(g, 3u) << 1);
    g->dp = own_page;
    g->x = (uint8_t)g->x;
}

ROUTINE(queue_menu_icon) {
    set_ram8(g, 1u, (uint8_t)g->a);
    set_ram8(g, 0u, 0u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 8u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 4u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 11u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 4u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom16(g, DRAW_MENU_ICON_TILEMAP_QUEUE + g->x));
    set_ram16(g, WRAM_TILEMAP_QUEUE + 9u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom16(g, DRAW_MENU_ICON_TILEMAP_QUEUE + g->x) + 0x0020u);
    uint16_t value_2 = rom16(g, DRAW_MENU_ICON_DATA + g->x) | ram16(g, 0u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value_2);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 6u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value_2 + 1u);
    uint16_t value = (value_2 + 0x0010u) + ((rom16(g, DRAW_MENU_ICON_TILEMAP_QUEUE + g->x) >= 0xFFE0u) ? 1u : 0u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 12u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 14u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value + 1u);
    add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 16);
}

ROUTINE(draw_sub_tank_title) {
    set_ram8(g, 1u, (uint8_t)g->a);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom16(g, DRAW_SUB_TANK_TITLE_TILEMAP_QUEUE));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x0Au);
    uint8_t index = 0u;
    uint8_t index_2 = ram8(g, WRAM_TILEMAP_QUEUE_SIZE) + 4u;
    while (rom8(g, DRAW_SUB_TANK_TITLE_DATA + index) != 0u) {
        set_ram8(g, WRAM_TILEMAP_QUEUE + index_2, rom8(g, DRAW_SUB_TANK_TITLE_DATA + index));
        set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + index_2, ram8(g, 1u));
        index = index + 1u;
        index_2 = index_2 + 2u;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, index_2);
}

ROUTINE(draw_lives) {
    uint8_t digit = (uint8_t)(ram8(g, WRAM_LIVES) + 0x56u + (g->c ? 1u : 0u));
    reg_write8(g, VMAIN_ADDRESS, 0x80u);
    reg_write16(g, VMADDL_ADDRESS, 0x58B5u);
    reg_write8(g, VMDATAL_ADDRESS, digit);
    reg_write8(g, VMDATAH_ADDRESS, 0x30u);
    reg_write16(g, VMADDL_ADDRESS, 0x58D5u);
    g->c = digit >= 0xF0u;
    set_a8(g, (uint8_t)(digit + 0x10u));
    reg_write8(g, VMDATAL_ADDRESS, (uint8_t)g->a);
    reg_write8(g, VMDATAH_ADDRESS, 0x30u);
}

ROUTINE(draw_sub_tanks) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t value = 0u;
    do {
        if ((ram8(g, WRAM_SUB_TANKS + index) & 0x80u) == 0u) {
            break;
        }
        uint8_t value_2 = ram8(g, WRAM_SUB_TANKS + index) & 0x0Fu;
        if (value_2 < 0x0Fu) {
            index_2 = value_2;
        } else {
            index_2 = 0x0Eu;
        }
        if ((uint8_t)((index << 1) + 0x16u) != obj8(g, OBJ_TYPE)) {
            value = 0x38u;
        } else {
            value = 0x2Cu;
        }
        set_a8(g, value);
        g->x = index;
        g->y = index_2;
        draw_sub_tank(g);
        index = index + 1u;
    } while (index != 4u);
}

ROUTINE(draw_sub_tank) {
    set_ram8(g, 6u, (uint8_t)g->a);
    set_ram8(g, 0u, (uint8_t)g->y);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 8u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom16(g, DRAW_SUB_TANK_TILEMAP_QUEUE + (uint8_t)((uint8_t)g->x << 1)));
    set_ram16(g, WRAM_TILEMAP_QUEUE + 9u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), rom16(g, DRAW_SUB_TANK_TILEMAP_QUEUE + (uint8_t)((uint8_t)g->x << 1)) + 0x0020u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 4u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 11u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 4u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 5u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 6u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 13u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 6u));
    set_ram8(g, WRAM_TILEMAP_QUEUE + 7u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, 6u) | 0x40u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 15u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram8(g, WRAM_TILEMAP_QUEUE + 7u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE)));
    uint8_t value = 0u;
    if (ram8(g, 0u) < 6u) {
        value = ram8(g, 0u) + 0x20u;
    } else {
        value = 0x26u;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE + 12u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 14u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value);
    uint8_t value_2 = 0u;
    if ((int8_t)(ram8(g, 0u) - 6u) < 0) {
        value_2 = 0x27u;
    } else {
        value_2 = ram8(g, 0u) + 0x21u;
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value_2);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 6u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), value_2);
    add_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, 16);
}

ROUTINE(draw_pause_health) {
    set_ram8(g, 7u, (uint8_t)g->a);
    set_ram8(g, 6u, 0u);
    set_ram8(g, WRAM_TILEMAP_QUEUE + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x80u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 1u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), 0x5953u);
    set_ram16(g, WRAM_TILEMAP_QUEUE + 4u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), ram16(g, 6u) | 0x0010u);
    set_ram8(g, 0u, ram8(g, WRAM_MAX_HEALTH) & 2u);
    set_ram8(g, 2u, ram8(g, WRAM_MAX_HEALTH) >> 2);
    set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + ram8(g, WRAM_TILEMAP_QUEUE_SIZE), (ram8(g, 2u) << 1) + 4u);
    set_ram8(g, 4u, ram8(g, WRAM_PLAYER_HEALTH));
    uint8_t index = ram8(g, WRAM_TILEMAP_QUEUE_SIZE) + 6u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    for (;;) {
        uint8_t value_3 = ram8(g, 4u);
        if (value_3 == 0u) {
            value = 0x11u;
        } else if (value_3 >= 4u) {
            set_ram8(g, 4u, value_3 - 4u);
            value = 0x15u;
        } else {
            set_ram8(g, 4u, 0u);
            value_2 = value_3 + 0x11u;
            value = value_2;
        }
        set_ram8(g, WRAM_TILEMAP_QUEUE + index, value);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + index, ram8(g, 7u));
        add_ram8(g, 2u, -1);
        if (ram8(g, 2u) == 0u) {
            break;
        }
        index = index + 2u;
    }
    if (ram8(g, 0u) != 0u) {
        set_ram8(g, WRAM_TILEMAP_QUEUE + (uint8_t)(index + 2u), ram8(g, 4u) + 0x17u);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + (uint8_t)(index + 2u), ram8(g, 7u));
    } else {
        set_ram8(g, WRAM_TILEMAP_QUEUE + (uint8_t)(index + 2u), 0x16u);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 1u + (uint8_t)(index + 2u), ram8(g, 7u));
    }
    set_ram8(g, WRAM_TILEMAP_QUEUE_SIZE, index + 4u);
}

static void tilemap_transfer(Game *g, uint8_t mode, uint8_t target) {
    nmi_off(g);
    reg_write8(g, HDMAEN_ADDRESS, 0u);
    reg_write8(g, VMAIN_ADDRESS, 0x80u);
    reg_write8(g, BBAD0_ADDRESS, target);
    reg_write8(g, A1B0_ADDRESS, 0x7Fu);
    reg_write8(g, DMAP0_ADDRESS, mode);
    reg_write16(g, A1T0L_ADDRESS, 0xA400u);
    reg_write16(g, DAS0L_ADDRESS, 0x1000u);
    reg_write16(g, VMADDL_ADDRESS, 0x5800u);
    g->a = 0x5800u;
}

static void run_transfer(Game *g) {
    set_a8(g, 1u);
    reg_write8(g, MDMAEN_ADDRESS, 1u);
    nmi_on(g);
}

ROUTINE(save_back_tilemap) {
    tilemap_transfer(g, 0x81u, 0x39u);
    set_a8(g, reg_read8(g, VMDATAHREAD_ADDRESS));
    run_transfer(g);
}

ROUTINE(load_back_tilemap) {
    tilemap_transfer(g, 0x01u, 0x18u);
    run_transfer(g);
}

ROUTINE(apply_menu_weapon) {
    if (((ram8(g, WRAM_PLAYER_FLAGS) & 2u) | ram8(g, WRAM_PLAYER_CHARACTER)) != 0u) {
        set_obj8(g, OBJ_TYPE, 0u);
    }
    if (ram8(g, WRAM_PLAYER_WEAPON) != obj8(g, OBJ_TYPE) && (int8_t)(obj8(g, OBJ_TYPE) - 0x16u) < 0) {
        if (obj8(g, OBJ_TYPE) < 0x16u) {
            drop_hyper_charge_long(g);
            set_ram8(g, WRAM_PLAYER_WEAPON, obj8(g, OBJ_TYPE));
            if (ram8(g, WRAM_PLAYER_WEAPON) != 0u) {
                queue_weapon_tiles(g);
            } else {
                queue_player_tiles(g);
            }
            g->x = 0x0030u;
            g->y = (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x40u);
            load_palette_set_at(g);
            release_parasitic_bomb_targets(g);
            release_caught_enemies(g);
            clear_shots(g);
            set_ram8(g, WRAM_PLAYER_CHARGE_TIME, 0u);
            set_ram8(g, WRAM_PLAYER_CHARGE_STATE, 0u);
            set_ram8(g, WRAM_PLAYER_FIRST_SHOT_READY, 0u);
            set_ram8(g, WRAM_PLAYER_SECOND_SHOT_READY, 0u);
            set_ram8(g, WRAM_PLAYER_SABRE_READY, 0u);
            set_ram8(g, WRAM_PLAYER_SHOT_LIMIT, rom8(g, APPLY_MENU_WEAPON_PLAYER_SHOT_LIMIT + (obj8(g, OBJ_TYPE) >> 1)));
            set_ram8(g, WRAM_PLAYER_SHOT_COUNT, 0u);
            set_ram8(g, WRAM_PLAYER_DASH_SHOT_COUNT, 0u);
            if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x6Eu || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x70u || ram8(g, WRAM_PLAYER_SUB_STATE) == 0x72u) {
                if ((ram8(g, WRAM_PLAYER_SOLID_SIDES) & 4u) == 0u) {
                    set_ram8(g, WRAM_PLAYER_SUB_STATE, 8u);
                } else {
                    set_ram8(g, WRAM_PLAYER_SUB_STATE, 0u);
                }
                set_ram8(g, WRAM_PLAYER_STEP, 0u);
            }
            set_ram8(g, WRAM_PAUSE_REQUEST, ram8(g, WRAM_PAUSE_REQUEST) | 0x40u);
        }
    } else {
        queue_same_weapon_tiles(g);
    }
    load_weapon_palette_long(g);
}

ROUTINE(apply_menu_weapon_unused_return) {
    (void)g;
}

ROUTINE(release_parasitic_bomb_targets) {
    if (obj8(g, 0x35u) == 4u) {
        uint16_t index = 0x10D8u;
        do {
            if (near16(g, index) != 0u && near8(g, index + OBJ_TYPE) == 0x1Eu) {
                set_near16(g, near16(g, index + 0x38u) + OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x0180u);
                set_obj8(g, OBJ_VISIBLE, 0u);
            }
            index = index + 0x0040u;
        } while (index < 0x1318u);
    }
}

ROUTINE(release_caught_enemies) {
    if (obj8(g, 0x35u) == 0u || obj8(g, 0x35u) == 0x12u) {
        uint16_t index = 0x10D8u;
        uint16_t own_page = 0u;
        do {
            if (near8(g, index) != 0u && near8(g, index + OBJ_TYPE) == 5u) {
                set_near8(g, near16(g, index + 0x38u) + OBJ_INVULNERABLE, 0u);
                set_near8(g, near16(g, index + 0x38u) + OBJ_STATE, 2u);
                own_page = g->dp;
                g->dp = near16(g, index + 0x38u);
                restore_own_palette_long(g);
                g->dp = own_page;
            }
            index = index + 0x0040u;
        } while (index < 0x1318u);
    }
}

ROUTINE(release_next_caught_enemy) {
    set_ram8(g, WRAM_PLAYER_DRILL_COUNT, 0u);
    uint16_t index = g->x;
    bool leaving = false;
    do {
        set_near8(g, near16(g, index + 0x38u) + OBJ_INVULNERABLE, 0u);
        set_near8(g, near16(g, index + 0x38u) + OBJ_STATE, 2u);
        uint16_t own_page = g->dp;
        g->dp = near16(g, index + 0x38u);
        restore_own_palette_long(g);
        g->dp = own_page;
        uint16_t index_2 = index;
        leaving = false;
        while ((uint16_t)(index_2 + 0x0040u) < 0x1318u) {
            index_2 = index_2 + 0x0040u;
            if (near8(g, index_2) != 0u && near8(g, index_2 + OBJ_TYPE) == 5u) {
                index = index_2;
                leaving = true;
                break;
            }
        }
    } while (leaving);
}

ROUTINE(release_caught_unused_return) {
    (void)g;
}
