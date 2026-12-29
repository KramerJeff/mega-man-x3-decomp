#include "effects/common.h"

#define OPEN_WIDTH OBJ_X_SPEED
#define OPEN_HEIGHT (OBJ_X_SPEED + 1u)
#define LINE_TABLE 0x0952u
#define LINE_TABLE_START 0x0902u
#define SAVED_COLOURS 0x1BC00u
#define CHANGED 0x0000u

static void set_bits(Game *g, uint32_t at, uint8_t bits) {
    set_ram8(g, at, (uint8_t)(ram8(g, at) | bits));
}

ROUTINE(message_window_split_line) {
    set_ram8(g, LINE_TABLE + g->x, 0x7Fu);
    set_ram8(g, LINE_TABLE + 1u + g->x, ram8(g, CHANGED));
    g->x = (uint8_t)(g->x + 2u);
    set_a8(g, (uint8_t)(g->a - 0x7Fu));
}

static uint8_t split_long(Game *g, uint8_t lines) {
    if (lines < 0x80u) {
        return lines;
    }
    set_a8(g, lines);
    message_window_split_line(g);
    return (uint8_t)g->a;
}

static void put_line(Game *g, uint8_t lines, uint8_t edge) {
    set_ram8(g, LINE_TABLE + g->x, lines);
    set_ram8(g, LINE_TABLE + 1u + g->x, edge);
    g->x = (uint8_t)(g->x + 2u);
}

static void window_side(Game *g, bool right) {
    uint8_t height = obj8(g, OPEN_HEIGHT);
    uint8_t outside = right ? 0x00u : 0xFFu;
    uint8_t lines[3];
    lines[0] = (uint8_t)(obj8(g, OBJ_X) - height);
    lines[1] = (uint8_t)(height * 2u);
    lines[2] = (uint8_t)(0xE0u - obj8(g, OBJ_X) - height);
    for (int part = 0; part < 3; part++) {
        uint8_t count = lines[part];
        if (count >= 0x80u) {
            if (!right) {
                g->y = 0xFFu;
                set_ram8(g, CHANGED, 0xFFu);
            } else {
                set_ram8(g, CHANGED, 0u);
            }
            count = split_long(g, count);
        }
        uint8_t edge = outside;
        if (part == 1 && !right) {
            edge = (uint8_t)(obj8(g, OBJ_X_SUB) - obj8(g, OPEN_WIDTH));
            if (edge & 0x80u) {
                edge = 0u;
            }
        } else if (part == 1) {
            edge = (uint8_t)(obj8(g, OBJ_X_SUB) + obj8(g, OPEN_WIDTH));
            if (!(edge & 0x80u)) {
                edge = 0xFFu;
            }
        }
        put_line(g, count, edge);
    }
    set_ram8(g, LINE_TABLE + g->x, 0u);
}

ROUTINE(message_window_build_lines) {
    g->x = 0u;
    window_side(g, false);
    g->x = (uint8_t)(g->x + 1u);
    set_ram16(g, WRAM_HDMA_CHANNELS + 10u, (uint16_t)(g->x + LINE_TABLE_START));
    window_side(g, true);
}

ROUTINE(message_window_start_save_palette) {
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_bits(g, WRAM_TILEMAP_DIRTY, 4u);
    for (uint32_t i = 0; i < 0x20u; i++) {
        set_ram8(g, SAVED_COLOURS + i, ram8(g, WRAM_PALETTE + i));
    }
    g->x = 0x20u;
    g->y = 0x20u;
}

static void open_side(Game *g, uint32_t target, uint32_t size) {
    if (obj8(g, target) != obj8(g, size)) {
        add_ram8(g, CHANGED, 1);
        add_obj8(g, size, 1);
    }
}

ROUTINE(message_window_open) {
    set_ram8(g, CHANGED, 0u);
    open_side(g, OBJ_Y_SUB, OPEN_WIDTH);
    open_side(g, OBJ_Y, OPEN_HEIGHT);
    if (ram8(g, CHANGED) == 0u) {
        set_a8(g, obj8(g, OBJ_X + 1u));
        start_message(g);
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    message_window_build_lines(g);
}

ROUTINE(message_window_wait) {
    if (ram8(g, WRAM_MESSAGE_RUNNING) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(update_message_window) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        g->x = obj8(g, OBJ_SUB_STATE);
        switch (g->x) {
        case 0u: message_window_start_upload(g); break;
        case 2u: message_window_start_save_palette(g); break;
        case 4u: message_window_start_show(g); break;
        default: break;
        }
        return;
    }
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: message_window_open(g); break;
    case 2u: message_window_wait(g); break;
    case 4u: message_window_close(g); break;
    case 6u: message_window_end(g); break;
    default: break;
    }
}

ROUTINE(message_window_start_upload) {
    uint8_t index = 0u;
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        g->y = 0x000Eu;
        queue_uploads_long(g);
        uint16_t second = g->y;
        message_window_already_open(g);
        if (!g->z) {
            index = second;
        } else {
            set_ram8(g, WRAM_WINDOW_OBJ, 0u);
            index = second;
        }
    }
    g->y = index;
}

ROUTINE(message_window_start_show) {
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    if ((ram8(g, WRAM_MESSAGE_STATE) & 1u) != 0u) {
        uint8_t index = 6u;
        do {
            set_ram16(g, WRAM_PALETTE + index, rom16(g, MESSAGE_WINDOW_START_SHOW_PALETTE + index));
            index = index - 2u;
        } while ((index & 0x80u) == 0u);
        add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    } else {
        g->y = 0x011Cu;
        load_palette_set(g);
    }
    reg_write8(g, BGMODE, 1u);
    save_window_settings(g);
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 4u);
    set_ram8(g, WRAM_WINDOW_BG12, 0x22u);
    set_ram8(g, WRAM_WINDOW_BG34, 0u);
    set_ram8(g, WRAM_WINDOW_OBJ, 2u);
    reg_write8(g, WBGLOG, 0u);
    set_ram8(g, WRAM_WINDOW_BACK_LOGIC, 0u);
    reg_write8(g, WOBJLOG, 0u);
    set_ram8(g, WRAM_WINDOW_SPRITE_LOGIC, 0u);
    reg_write8(g, TMW, 0x13u);
    set_ram8(g, WRAM_WINDOW_MAIN, 0x13u);
    set_ram8(g, WRAM_COLOUR_SELECT, 0x80u);
    set_ram8(g, WRAM_COLOUR_MATH, 0xA0u);
    set_ram8(g, WRAM_FIXED_RED, 0x3Fu);
    set_ram8(g, WRAM_FIXED_GREEN, 0x5Fu);
    set_ram8(g, WRAM_FIXED_BLUE, 0x9Fu);
    message_window_already_open(g);
    if (!g->z) {
        set_obj8(g, OBJ_X_SPEED, obj8(g, OBJ_Y_SUB));
        set_obj8(g, OBJ_X_SPEED + 1u, obj8(g, OBJ_Y));
    } else {
        reg_write8(g, WH0, 0xFFu);
        reg_write8(g, WH1, 0u);
        set_obj8(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    }
    if ((ram8(g, WRAM_STAGE) | ram8(g, WRAM_CHECKPOINT)) != 0u) {
        clear_shots_keep_switch_lock(g);
    }
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, 1);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x000000u + 0x08D1u, 0x060000u + (uint16_t)MESSAGE_WINDOW_START_SHOW_DATA, 0x000Eu);
    g->db = 0u;
    g->db = own_bank;
    g->y = 0x00DFu;
    message_window_build_lines(g);
}

ROUTINE(message_window_close) {
    uint16_t second = g->y;
    message_window_stays_open(g);
    uint8_t index = 0u;
    if (!g->z) {
        set_ram8(g, 0u, 0u);
        if (obj8(g, OBJ_X_SPEED) != 0u) {
            add_ram8(g, 0u, 1);
            add_obj8(g, OBJ_X_SPEED, -1);
        }
        if (obj8(g, OBJ_X_SPEED + 1u) != 0u) {
            add_ram8(g, 0u, 1);
            add_obj8(g, OBJ_X_SPEED + 1u, -1);
        }
        if (ram8(g, 0u) != 1u) {
            message_window_build_lines(g);
            index = (uint8_t)g->y;
            g->y = index;
            return;
        }
    }
    if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
        index = second;
        g->y = index;
        return;
    }
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0x7Fu);
    reg_write8(g, BGMODE, 9u);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 4u);
    message_window_stays_open(g);
    if (!g->z) {
        reg_write8(g, W12SEL, 0u);
        set_ram8(g, WRAM_WINDOW_BG12, 0u);
        set_ram8(g, WRAM_COLOUR_SELECT, 0u);
        set_ram8(g, WRAM_COLOUR_MATH, 0u);
        reg_write8(g, COLDATA, 0xE0u);
        set_ram8(g, WRAM_FIXED_RED, 0x20u);
        set_ram8(g, WRAM_FIXED_GREEN, 0x40u);
        set_ram8(g, WRAM_FIXED_BLUE, 0x80u);
        set_ram8(g, WRAM_HDMA_CHANNELS, 0u);
        set_ram8(g, WRAM_HDMA_CHANNELS + 7u, 0u);
        if ((ram8(g, WRAM_STAGE) | ram8(g, WRAM_CHECKPOINT)) == 0u) {
            return;
        }
    }
    add_ram8(g, WRAM_PAUSE_OFF, -1);
    add_ram8(g, WRAM_WEAPON_SWITCH_OFF, -1);
}

ROUTINE(message_window_end) {
    uint16_t second = g->y;
    message_window_stays_open(g);
    uint8_t index = 0u;
    if (g->z) {
        index = second;
    } else {
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
        set_ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS, 0u);
        uint8_t own_bank = g->db;
        copy_bytes(g, 0x000000u + 0x0300u, 0x7F0000u + 0xBC00u, 0x0020u);
        g->db = 0u;
        g->db = own_bank;
        add_ram8(g, WRAM_PALETTE_DIRTY, 1);
        load_window_settings(g);
        index = 0x20u;
    }
    message_window_stays_open(g);
    if (g->z) {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 8u);
    } else {
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xF3u);
    }
    g->y = index;
    remove_object(g);
}

ROUTINE(open_message_window) {
    set_ram8(g, 0x0008u, (uint8_t)g->a);
    set_ram8(g, 0x0000u, 0x80u);
    set_ram8(g, 0x0002u, 0x50u);
    set_ram8(g, 0x0004u, 0x58u);
    set_ram8(g, 0x0006u, 0x30u);
    open_message_window_at(g);
}

ROUTINE(open_message_window_at) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x2Au);
        add_ram8(g, WRAM_PAUSE_OFF, 1);
        set_ram8(g, 0x1CD4Bu, ram8(g, WRAM_MAIN_LAYERS));
        set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
        set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) | 0x80u);
        set_near8(g, g->x + OBJ_X_SUB, ram8(g, 0u));
        set_near8(g, g->x + OBJ_X, ram8(g, 2u));
        set_near8(g, g->x + OBJ_Y_SUB, ram8(g, 4u));
        set_near8(g, g->x + OBJ_Y, ram8(g, 6u));
        set_near8(g, g->x + OBJ_X + 1u, ram8(g, 8u));
    }
    set_ram8(g, WRAM_MESSAGE_STATE, ram8(g, WRAM_MESSAGE_STATE) & 0xFEu);
    g->y = (uint8_t)second;
}

ROUTINE(message_window_stays_open) {
    g->z = ((ram8(g, WRAM_MESSAGE_FLAGS + 1u) ^ 4u) & 4u) == 0u;
}

ROUTINE(message_window_already_open) {
    g->z = (ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 8u) == 0u;
}

ROUTINE(check_stage_flag_unused) {
    message_window_stays_open(g);
}
