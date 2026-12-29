#include "game/common.h"

#define SHOWN 0x00u
#define MODE 0x01u
#define COLUMN 0x04u
#define ROW 0x07u
#define DIGITS 0x0Cu
#define VALUES 0x1Cu
#define TIMER 0x41u
#define PARTS 0x2Cu
#define EXTRA (PARTS + 3u)
#define PART_COUNT 6u
#define WRONG_SOUND 0x5Au
#define OWNED 0x40u
#define SCRATCH 0x3Cu
#define PARITY 0x3Du
#define INDEX 0x3Eu
#define FIRST_DIGIT_PAGE 0x1818u
#define END_DIGIT_PAGE 0x1A18u
#define BUTTON_PAGE 0x1A18u
#define PALETTE_PAGE_1 0x1A38u
#define PALETTE_PAGE_2 0x1A58u
#define DATA_BANK 0x060000u

static void set_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, MODE, mode);
}

ROUTINE(run_password_entry) {
    uint16_t own_page = g->dp;
    for (;;) {
        g->dp = 0x1E58u;
        switch (obj8(g, OBJ_STATE)) {
        case 0u: password_entry_load(g); break;
        case 2u: password_entry_fade_in(g); break;
        case 4u: password_entry_edit(g); break;
        case 6u: password_entry_accepted(g); break;
        case 8u: password_entry_leave(g); break;
        case 0x0Au: password_entry_wrong(g); break;
        case 0x0Cu: password_entry_cancel(g); break;
        default: break;
        }
        find_password_digits(g);
        if (obj8(g, OBJ_ACTIVE) == 0u) {
            break;
        }
        update_password_cursor(g);
        draw_password_digits(g);
        draw_password_button_long(g);
        step_password_palettes(g);
        g->dp = 0u;
        draw_all_sprites(g);
        task_yield(g);
    }
    g->dp = 0u;
    draw_all_sprites(g);
    task_yield(g);
    g->dp = own_page;
}

ROUTINE(password_entry_load) {
    clear_objects(g);
    add_obj8(g, OBJ_ACTIVE, 1);
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_obj8(g, 0x40u, 0u);
    set_obj8(g, 0x41u, 0u);
    set_a8(g, 0x1Eu);
    sound_play_song_long(g);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    g->y = 0x007Cu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x004Au;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0056u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00CEu;
    load_palette_set(g);
    g->x = 0x0040u;
    g->y = 0x0142u;
    load_palette_set_at(g);
    set_ram8(g, WRAM_PALETTE, 0u);
    set_ram8(g, WRAM_PALETTE + 1u, 0u);
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCFE0u, 0x7E0000u + 0xFFCBu, 0x0010u);
    g->db = 0x7Fu;
    g->db = own_bank;
    g->dp = own_page;
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    uint8_t index = 0x0Fu;
    do {
        set_obj8(g, OBJ_Y_SPEED + index, ram8(g, 0xFFCBu + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
    start_password_palettes(g);
}

ROUTINE(password_entry_fade_in) {
    uint16_t page = g->dp;
    g->dp = 0u;
    fade_in(g);
    g->dp = page;
    set_mode(g, 4u);
}

ROUTINE(password_entry_edit) {
    move_password_cursor(g);
    set_obj8(g, OBJ_X_SUB, obj8(g, OBJ_X_SUB) & 3u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_Y_SUB) & 0x80u) == 0u) {
        if ((int8_t)(obj8(g, OBJ_Y_SUB) - 5u) < 0) {
            value = obj8(g, OBJ_Y_SUB);
        } else {
            value = 0u;
        }
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_Y_SUB, value);
    if ((ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Cu);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x40u) != 0u) {
        if (obj8(g, OBJ_Y_SUB) == 4u) {
            read_password(g);
            if (!g->z) {
                set_obj8(g, 0x40u, 9u);
                set_obj8(g, 0x41u, 0x3Cu);
                set_obj8(g, OBJ_STATE, 0x0Au);
                return;
            }
            index = 0x0Fu;
            do {
                set_ram8(g, 0xFFCBu + index, obj8(g, OBJ_Y_SPEED + index));
                index = index - 1u;
            } while ((index & 0x80u) == 0u);
            play_sound_centred(g, 0x1Du);
            set_obj8(g, 0x40u, 8u);
            set_obj8(g, 0x41u, 0x3Cu);
            set_obj8(g, OBJ_STATE, 6u);
            return;
        }
        set_obj8(g, OBJ_Y_SPEED + (uint8_t)((obj8(g, OBJ_Y_SUB) << 2) + obj8(g, OBJ_X_SUB)), (obj8(g, OBJ_Y_SPEED + (uint8_t)((obj8(g, OBJ_Y_SUB) << 2) + obj8(g, OBJ_X_SUB))) + 1u) & 7u);
    }
    if ((ram8(g, WRAM_PAD1_PRESSED + 1u) & 0x10u) == 0u || (obj8(g, OBJ_Y_SUB) != 4u && obj8(g, OBJ_Y_SUB) >= 4u)) {
        return;
    }
    read_password(g);
    if (!g->z) {
        set_obj8(g, 0x40u, 9u);
        set_obj8(g, 0x41u, 0x3Cu);
        set_obj8(g, OBJ_STATE, 0x0Au);
        return;
    }
    index = 0x0Fu;
    do {
        set_ram8(g, 0xFFCBu + index, obj8(g, OBJ_Y_SPEED + index));
        index = index - 1u;
    } while ((index & 0x80u) == 0u);
    play_sound_centred(g, 0x1Du);
    set_obj8(g, 0x40u, 8u);
    set_obj8(g, 0x41u, 0x3Cu);
    set_obj8(g, OBJ_STATE, 6u);
}

static bool timer_ran_out(Game *g) {
    uint8_t left = (uint8_t)(obj8(g, TIMER) - 1u);
    set_obj8(g, TIMER, left);
    return left == 0u;
}

ROUTINE(password_entry_accepted) {
    if (timer_ran_out(g)) {
        set_obj8(g, TIMER, 1u);
        set_mode(g, 8u);
    }
}

ROUTINE(password_entry_leave) {
    g->y = 4u;
    sound_fade_out(g);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    fade_out(g);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 7u);
    task_yield(g);
    g->dp = own_page;
    prepare_scene(g);
    set_ram8(g, 0x1CFE0u, 0u);
}

ROUTINE(password_entry_wrong) {
    if (timer_ran_out(g)) {
        set_mode(g, 4u);
    }
}

ROUTINE(password_entry_cancel) {
    g->y = 4u;
    sound_fade_out(g);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    fade_out(g);
    g->dp = own_page;
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7E0000u + 0xFFCBu, 0x7F0000u + 0xCFE0u, 0x0010u);
    g->db = 0x7Eu;
    g->db = own_bank;
    set_obj8(g, OBJ_ACTIVE, 0u);
    set_ram8(g, 0x1CFE0u, 1u);
}

ROUTINE(run_password_display) {
    uint16_t own_page = g->dp;
    for (;;) {
        g->dp = 0x1E58u;
        switch (obj8(g, OBJ_STATE)) {
        case 0u: password_display_load(g); break;
        case 2u: password_display_fade_in(g); break;
        case 4u: password_display_wait(g); break;
        case 6u: password_display_leave(g); break;
        default: break;
        }
        if (obj8(g, OBJ_ACTIVE) == 0u) {
            break;
        }
        g->dp = 0u;
        draw_password_digits(g);
        step_password_palettes(g);
        draw_all_sprites(g);
        task_yield(g);
    }
    g->dp = 0u;
    draw_all_sprites(g);
    task_yield(g);
    g->dp = own_page;
}

ROUTINE(password_display_load) {
    clear_objects(g);
    add_obj8(g, OBJ_ACTIVE, 1);
    set_obj8(g, OBJ_Y_SUB, 4u);
    set_obj8(g, OBJ_X_SUB, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    make_password(g);
    set_a8(g, 0x1Eu);
    sound_play_song_long(g);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    g->y = 0x007Cu;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x004Au;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x0056u;
    load_graphics_set(g);
    task_yield(g);
    g->y = 0x00CEu;
    load_palette_set(g);
    g->x = 0x0040u;
    g->y = 0x0142u;
    load_palette_set_at(g);
    set_ram8(g, WRAM_PALETTE, 0u);
    set_ram8(g, WRAM_PALETTE + 1u, 0u);
    g->dp = own_page;
    start_password_palettes(g);
}

ROUTINE(password_display_fade_in) {
    uint16_t page = g->dp;
    g->dp = 0u;
    set_ram8(g, WRAM_BRIGHTNESS, 0u);
    fade_in(g);
    g->dp = page;
    set_mode(g, 4u);
}

ROUTINE(password_display_wait) {
    set_a8(g, ram8(g, WRAM_PAD1_HELD + 1u) & 0xD0u);
    if ((uint8_t)g->a == 0u) {
        set_a8(g, ram8(g, WRAM_PAD1_HELD) & 0xC0u);
        if ((uint8_t)g->a == 0u) {
            return;
        }
    }
    set_mode(g, 6u);
}

ROUTINE(password_display_leave) {
    g->y = 4u;
    sound_fade_out(g);
    uint16_t own_page = g->dp;
    g->dp = 0u;
    fade_out(g);
    set_ram8(g, WRAM_TILEMAP_DIRTY, ram8(g, WRAM_TILEMAP_DIRTY) | 7u);
    task_yield(g);
    g->dp = own_page;
    set_obj8(g, OBJ_ACTIVE, 0u);
    set_obj8(g, OBJ_STATE, 0u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    prepare_scene(g);
}

ROUTINE(make_password) {
    set_obj8(g, OBJ_Y_SPEED, ram8(g, WRAM_ARMOUR));
    set_obj8(g, OBJ_Y_SPEED + 1u, ram8(g, WRAM_HEART_TANKS));
    set_obj8(g, OBJ_Y_ACCEL, 0u);
    uint8_t index = 0x0Eu;
    do {
        set_obj8(g, OBJ_Y_ACCEL, (obj8(g, OBJ_Y_ACCEL) << 1) | (((ram8(g, WRAM_WEAPON_ENERGY + index) & 0x40u) != 0u) ? 1u : 0u));
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_obj8(g, OBJ_Y_ACCEL, obj8(g, OBJ_Y_ACCEL) ^ 0xFFu);
    if (ram8(g, WRAM_OPENING_DONE) != 0u) {
        set_obj8(g, OBJ_HITBOX + 1u, obj8(g, OBJ_HITBOX + 1u) | 0x40u);
    }
    random(g);
    set_obj8(g, OBJ_X_ACCEL, (uint8_t)g->a & 3u);
    if ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) | 4u);
    }
    set_obj8(g, OBJ_HITBOX + 1u, obj8(g, OBJ_HITBOX + 1u) | ((ram8(g, WRAM_PROGRESS_FLAGS) & 0x40u) << 1));
    set_obj8(g, OBJ_HITBOX + 1u, obj8(g, OBJ_HITBOX + 1u) | (ram8(g, WRAM_RIVALS_BEATEN) & 0x3Fu));
    set_obj8(g, OBJ_HITBOX, obj8(g, OBJ_HITBOX) | ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS));
    uint8_t value = obj8(g, OBJ_Y_SPEED);
    uint8_t index_2 = 8u;
    uint8_t index_3 = 0u;
    uint8_t index_4 = 0u;
    for (;;) {
        if ((value & 1u) == 0u) {
            index_4 = index_3;
        } else {
            index_4 = index_3 + 1u;
        }
        value = value >> 1;
        index_2 = index_2 - 1u;
        if (index_2 == 0u) {
            break;
        }
        index_3 = index_4;
    }
    set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) | ((index_4 & 1u) << 3));
    uint8_t value_2 = obj8(g, OBJ_Y_SPEED + 1u);
    uint8_t index_5 = 8u;
    uint8_t index_6 = 0u;
    uint8_t index_7 = 0u;
    for (;;) {
        if ((value_2 & 1u) == 0u) {
            index_7 = index_6;
        } else {
            index_7 = index_6 + 1u;
        }
        value_2 = value_2 >> 1;
        index_5 = index_5 - 1u;
        if (index_5 == 0u) {
            break;
        }
        index_6 = index_7;
    }
    set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) | ((index_7 & 1u) << 4));
    uint8_t value_3 = obj8(g, OBJ_Y_ACCEL);
    uint8_t index_8 = 8u;
    uint8_t index_9 = 0u;
    uint8_t index_10 = 0u;
    for (;;) {
        if ((value_3 & 1u) == 0u) {
            index_10 = index_9;
        } else {
            index_10 = index_9 + 1u;
        }
        value_3 = value_3 >> 1;
        index_8 = index_8 - 1u;
        if (index_8 == 0u) {
            break;
        }
        index_9 = index_10;
    }
    set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) | ((index_10 & 1u) << 5));
    uint8_t value_4 = obj8(g, OBJ_HITBOX + 1u);
    uint8_t index_11 = 8u;
    uint8_t index_12 = 0u;
    uint8_t index_13 = 0u;
    for (;;) {
        if ((value_4 & 1u) == 0u) {
            index_13 = index_12;
        } else {
            index_13 = index_12 + 1u;
        }
        value_4 = value_4 >> 1;
        index_11 = index_11 - 1u;
        if (index_11 == 0u) {
            break;
        }
        index_12 = index_13;
    }
    set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) | ((index_13 & 1u) << 6));
    uint8_t value_5 = obj8(g, OBJ_HITBOX);
    uint8_t index_14 = 8u;
    uint8_t index_15 = 0u;
    uint8_t index_16 = 0u;
    for (;;) {
        if ((value_5 & 1u) == 0u) {
            index_16 = index_15;
        } else {
            index_16 = index_15 + 1u;
        }
        value_5 = value_5 >> 1;
        index_14 = index_14 - 1u;
        if (index_14 == 0u) {
            break;
        }
        index_15 = index_16;
    }
    set_obj8(g, OBJ_X_ACCEL, obj8(g, OBJ_X_ACCEL) | ((index_16 & 1u) << 7));
    set_obj8(g, 0x3Cu, obj8(g, OBJ_X_ACCEL) & 3u);
    set_obj8(g, 0x3Cu, (obj8(g, 0x3Cu) << 4) | obj8(g, 0x3Cu));
    set_obj8(g, OBJ_Y_SPEED, obj8(g, OBJ_Y_SPEED) ^ obj8(g, 0x3Cu));
    set_obj8(g, OBJ_Y_SPEED + 1u, obj8(g, OBJ_Y_SPEED + 1u) ^ obj8(g, 0x3Cu));
    set_obj8(g, OBJ_Y_ACCEL, obj8(g, OBJ_Y_ACCEL) ^ obj8(g, 0x3Cu));
    set_obj8(g, OBJ_HITBOX + 1u, obj8(g, OBJ_HITBOX + 1u) ^ obj8(g, 0x3Cu));
    set_obj8(g, OBJ_HITBOX, obj8(g, OBJ_HITBOX) ^ obj8(g, 0x3Cu));
    uint8_t index_17 = 0x0Fu;
    do {
        set_obj8(g, 0x3Cu, 0u);
        if (rom8(g, MAKE_PASSWORD_DATA + index_17) != 0u) {
            set_obj8(g, 0x3Cu, (obj8(g, 0x3Cu) << 1) | (((rom8(g, MAKE_PASSWORD_DATA + index_17) & obj8(g, OBJ_Y_SPEED)) >= rom8(g, MAKE_PASSWORD_DATA + index_17)) ? 1u : 0u));
        }
        if (rom8(g, MAKE_PASSWORD_DATA_2 + index_17) != 0u) {
            set_obj8(g, 0x3Cu, (obj8(g, 0x3Cu) << 1) | (((rom8(g, MAKE_PASSWORD_DATA_2 + index_17) & obj8(g, OBJ_Y_SPEED + 1u)) >= rom8(g, MAKE_PASSWORD_DATA_2 + index_17)) ? 1u : 0u));
        }
        if (rom8(g, MAKE_PASSWORD_DATA_3 + index_17) != 0u) {
            set_obj8(g, 0x3Cu, (obj8(g, 0x3Cu) << 1) | (((rom8(g, MAKE_PASSWORD_DATA_3 + index_17) & obj8(g, OBJ_Y_ACCEL)) >= rom8(g, MAKE_PASSWORD_DATA_3 + index_17)) ? 1u : 0u));
        }
        if (rom8(g, MAKE_PASSWORD_DATA_4 + index_17) != 0u) {
            set_obj8(g, 0x3Cu, (obj8(g, 0x3Cu) << 1) | (((rom8(g, MAKE_PASSWORD_DATA_4 + index_17) & obj8(g, OBJ_X_ACCEL)) >= rom8(g, MAKE_PASSWORD_DATA_4 + index_17)) ? 1u : 0u));
        }
        if (rom8(g, MAKE_PASSWORD_DATA_5 + index_17) != 0u) {
            set_obj8(g, 0x3Cu, (obj8(g, 0x3Cu) << 1) | (((rom8(g, MAKE_PASSWORD_DATA_5 + index_17) & obj8(g, OBJ_HITBOX)) >= rom8(g, MAKE_PASSWORD_DATA_5 + index_17)) ? 1u : 0u));
        }
        if (rom8(g, MAKE_PASSWORD_DATA_6 + index_17) != 0u) {
            set_obj8(g, 0x3Cu, (obj8(g, 0x3Cu) << 1) | (((rom8(g, MAKE_PASSWORD_DATA_6 + index_17) & obj8(g, OBJ_HITBOX + 1u)) >= rom8(g, MAKE_PASSWORD_DATA_6 + index_17)) ? 1u : 0u));
        }
        set_obj8(g, OBJ_SPAWN_FLAG + index_17, obj8(g, 0x3Cu));
        set_ram8(g, 0xFFCBu + index_17, rom8(g, PASSWORD_DIGIT_VALUES + (uint8_t)((index_17 << 3) + obj8(g, 0x3Cu))));
        index_17 = index_17 - 1u;
    } while ((index_17 & 0x80u) == 0u);
    g->x = index_17;
}

static void reject_password(Game *g) {
    clear_password_progress(g);
    play_sound_centred(g, WRONG_SOUND);
    g->z = false;
}

static uint8_t part(const Game *g, uint32_t i) {
    return obj8(g, PARTS + i);
}

static void read_password_parts(Game *g) {
    uint8_t key;
    for (uint32_t i = 0u; i < PART_COUNT; i++) {
        set_obj8(g, PARTS + i, 0u);
    }
    for (int at = 0x0F; at >= 0; at--) {
        set_obj8(g, INDEX, (uint8_t)at);
        set_obj8(g, SCRATCH, (uint8_t)(obj8(g, DIGITS + (uint32_t)at) << 5));
        g->y = 0u;
        read_password_bit(g);
        read_password_bit(g);
        read_password_bit(g);
    }
    set_obj8(g, INDEX, 0xFFu);
    key = (uint8_t)((obj8(g, EXTRA) & 3u) * 0x11u);
    for (uint32_t i = 0u; i < PART_COUNT; i++) {
        if (PARTS + i != EXTRA) {
            set_obj8(g, PARTS + i, part(g, i) ^ key);
        }
    }
}

static bool are_parities_right(Game *g) {
    static const uint8_t checked[] = {0u, 1u, 2u, 5u, 4u};
    for (uint32_t i = 0u; i < sizeof checked; i++) {
        set_obj8(g, SCRATCH, part(g, checked[i]));
        set_obj8(g, PARITY, obj8(g, EXTRA) >> (3u + i) & 1u);
        check_password_parity(g);
        if (!g->z) {
            return false;
        }
    }
    return true;
}

static void restore_sub_tanks(Game *g, uint8_t tanks) {
    uint32_t at = 0u;
    for (uint32_t i = 0u; i < 4u; i++) {
        set_ram8(g, WRAM_SUB_TANKS + i, 0u);
    }
    for (uint8_t left = tanks & 0xF0u; left != 0u; left = (uint8_t)(left << 1)) {
        if ((left & 0x80u) != 0u) {
            set_ram8(g, WRAM_SUB_TANKS + at++, 0x80u);
        }
    }
}

static void restore_health(Game *g, uint8_t hearts) {
    uint8_t count = 0u;
    set_ram8(g, WRAM_HEART_TANKS, hearts);
    for (uint8_t left = hearts; left != 0u; left >>= 1) {
        count = (uint8_t)(count + (left & 1u));
    }
    set_ram8(g, WRAM_MAX_HEALTH, (uint8_t)(count * 2u + 0x10u));
}

static void restore_weapons(Game *g, uint8_t missing) {
    for (uint32_t i = 0u; i < 8u; i++) {
        set_ram8(g, WRAM_WEAPON_ENERGY + i * 2u, (missing >> i & 1u) == 0u ? OWNED : 0u);
    }
    count_weapons_long(g);
    if ((uint8_t)g->a == 0xFFu) {
        set_ram8(g, WRAM_STORY_SCENES, ram8(g, WRAM_STORY_SCENES) | 0xE0u);
    } else if ((uint8_t)(ram8(g, 0x0001u) - 2u) < 0x80u) {
        set_ram8(g, WRAM_STORY_SCENES, ram8(g, WRAM_STORY_SCENES) | 0x60u);
    }
}

static void restore_chips(Game *g, uint8_t chips) {
    if ((chips & 0x20u) != 0u) {
        set_ram8(g, WRAM_HYPER_ENERGY + 1u, OWNED);
    }
    set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, chips);
    if ((chips & 0xF0u) == 0xF0u) {
        set_ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS, chips & 0x0Fu);
        set_ram8(g, WRAM_HYPER_ENERGY + 1u, 0u);
    }
}

static void restore_progress(Game *g) {
    set_ram8(g, WRAM_PROGRESS_FLAGS, 0u);
    set_ram8(g, WRAM_ARMOUR, part(g, 0u));
    restore_sub_tanks(g, part(g, 0u));
    restore_health(g, part(g, 1u));
    restore_weapons(g, part(g, 2u));
    set_ram8(g, WRAM_RIVALS_BEATEN, part(g, 5u) & 0x3Fu);
    restore_chips(g, part(g, 4u));
    set_ram8(g, WRAM_OPENING_DONE, part(g, 5u) & 0x40u);
    set_obj8(g, SCRATCH, (part(g, 5u) & 0x40u) != 0u ? 0u : part(g, 5u));
}

static bool is_new_game(const Game *g) {
    return (part(g, 0u) | part(g, 1u) | (part(g, 5u) & 0xBFu) | part(g, 4u)) == 0u && part(g, 2u) == 0xFFu;
}

ROUTINE(read_password) {
    uint8_t flags;
    read_password_parts(g);
    if (!are_parities_right(g)) {
        reject_password(g);
        return;
    }
    restore_progress(g);
    if (ram8(g, WRAM_OPENING_DONE) == 0u && !is_new_game(g)) {
        reject_password(g);
        return;
    }
    read_password_nothing(g);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
    flags = (part(g, 5u) & 0x80u) >> 1;
    set_ram8(g, WRAM_PROGRESS_FLAGS, flags);
    if ((obj8(g, EXTRA) & 0x04u) != 0u) {
        if (part(g, 2u) != 0u || flags == 0u) {
            reject_password(g);
            return;
        }
        set_ram8(g, WRAM_PROGRESS_FLAGS, flags | 0x80u);
    }
    set_ram8(g, WRAM_LIVES, 2u);
    set_ram8(g, WRAM_STAGE, 0u);
    g->z = true;
}

ROUTINE(read_password_bit) {
    uint8_t place = (uint8_t)g->y;
    uint8_t mask;
    for (;;) {
        g->x = (uint8_t)((uint8_t)(place << 4) + obj8(g, INDEX));
        mask = rom8(g, MAKE_PASSWORD_DATA + g->x);
        if (mask != 0u) {
            break;
        }
        place++;
    }
    set_a8(g, mask);
    g->x = place;
    g->c = (obj8(g, SCRATCH) & 0x80u) != 0u;
    set_obj8(g, SCRATCH, (uint8_t)(obj8(g, SCRATCH) << 1));
    if (g->c) {
        set_a8(g, (uint8_t)(mask | obj8(g, PARTS + g->x)));
        set_obj8(g, PARTS + g->x, (uint8_t)g->a);
    }
    g->y = (uint8_t)(place + 1u);
}

ROUTINE(find_password_digits) {
    int at;
    for (at = 0x0F; at >= 0; at--) {
        uint8_t digit = 7u;
        set_obj16(g, SCRATCH, (uint16_t)((uint16_t)(at << 3) + (uint16_t)PASSWORD_DIGIT_VALUES));
        while (mem8(g, DATA_BANK + obj16(g, SCRATCH) + digit) != obj8(g, VALUES + (uint32_t)at)) {
            digit--;
        }
        g->y = digit;
        set_a8(g, digit);
        set_obj8(g, DIGITS + (uint32_t)at, digit);
    }
    g->x = 0xFFu;
}

ROUTINE(check_password_parity) {
    uint8_t value = obj8(g, SCRATCH);
    uint8_t count = 0u;
    while (value != 0u) {
        count = (uint8_t)(count + (value & 1u));
        value >>= 1;
    }
    g->x = count;
    set_a8(g, (uint8_t)((count ^ obj8(g, PARITY)) & 1u));
    g->z = (uint8_t)g->a == 0u;
}

ROUTINE(read_password_unused_return) {
    (void)g;
}

ROUTINE(read_password_nothing) {
    (void)g;
}

ROUTINE(draw_password_digits) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    uint16_t at;
    for (at = FIRST_DIGIT_PAGE; at < END_DIGIT_PAGE; at = (uint16_t)(at + 0x20u)) {
        g->dp = at;
        g->a = at;
        g->x &= 0xFFu;
        g->y &= 0xFFu;
        draw_password_digit(g);
    }
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(draw_password_digit) {
    if (obj8(g, MODE) == 0u) {
        uint8_t place;
        set_obj8(g, MODE, (uint8_t)(obj8(g, MODE) + 1u));
        set_obj8(g, 0x18u, 0u);
        set_obj8(g, 0x16u, 0x55u);
        place = (uint8_t)((uint16_t)(g->dp - FIRST_DIGIT_PAGE) >> 5);
        set_obj8(g, 0x0Bu, place);
        set_obj8(g, ROW, (uint8_t)(place / 4u));
        g->x = place % 4u;
        set_obj8(g, 0x05u, rom8(g, DRAW_PASSWORD_DIGIT_DATA + g->x));
        set_obj8(g, 0x06u, 0u);
        g->x = obj8(g, ROW);
        set_obj8(g, 0x08u, rom8(g, DRAW_PASSWORD_DIGIT_DATA_2 + g->x));
        set_obj8(g, 0x09u, 0u);
    }
    if (ram8(g, WRAM_BACK_LAYER_STATE) != 0u) {
        set_obj8(g, 0x11u, 0x38u);
        set_a8(g, ram8(g, 0x1E98u));
    } else {
        g->x = obj8(g, 0x0Bu);
        set_ram8(g, 0x0000u, ram8(g, 0x1E64u + g->x));
        g->x = (uint8_t)((uint8_t)(obj8(g, 0x0Bu) << 3) + ram8(g, 0x0000u));
        g->x = rom8(g, PASSWORD_DIGIT_VALUES + g->x);
        set_obj8(g, 0x11u, rom8(g, DRAW_PASSWORD_DIGIT_DATA_3 + g->x) | 0x30u);
        set_a8(g, (uint8_t)g->x);
    }
    set_anim(g);
    draw_on_screen(g);
}

static void start_palette_zone(Game *g, uint16_t page, uint8_t zone) {
    g->dp = page;
    set_obj8(g, SHOWN, (uint8_t)(obj8(g, SHOWN) + 1u));
    set_obj8(g, 0x0Au, 0x33u);
    set_a8(g, zone);
    set_obj8(g, 0x0Bu, zone);
    set_obj8(g, 0x01u, 0u);
    set_obj8(g, 0x02u, 0u);
}

ROUTINE(start_password_palettes) {
    uint16_t page = g->dp;
    set_ram8(g, WRAM_PLAYER_HEALTH, 1u);
    start_palette_zone(g, PALETTE_PAGE_1, 0x49u);
    start_palette_zone(g, PALETTE_PAGE_2, 0x4Au);
    g->dp = page;
}

ROUTINE(step_password_palettes) {
    uint16_t page = g->dp;
    g->dp = PALETTE_PAGE_1;
    update_palette_zone(g);
    g->dp = PALETTE_PAGE_2;
    update_palette_zone(g);
    g->dp = page;
}

ROUTINE(draw_password_button_long) {
    uint16_t page = g->dp;
    bool c = g->c;
    bool z = g->z;
    bool n = g->n;
    bool v = g->v;
    g->dp = BUTTON_PAGE;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    draw_password_button(g);
    g->dp = page;
    g->c = c;
    g->z = z;
    g->n = n;
    g->v = v;
}

ROUTINE(draw_password_button) {
    uint8_t animation = 0x0Au;
    if (obj8(g, MODE) == 0u) {
        set_obj8(g, MODE, (uint8_t)(obj8(g, MODE) + 1u));
        set_obj8(g, 0x18u, 0u);
        set_obj8(g, 0x16u, 0x55u);
        set_obj8(g, 0x07u, 0u);
        set_obj8(g, 0x08u, 0xC3u);
        set_obj8(g, 0x09u, 0u);
    }
    set_obj8(g, 0x04u, 0u);
    set_obj8(g, 0x05u, 0x4Eu);
    set_obj8(g, 0x06u, 0u);
    g->x = ram8(g, WRAM_BACK_LAYER_STATE);
    if (g->x != 0u) {
        g->x = ram8(g, 0x1E98u);
        if (g->x != 8u) {
            set_obj8(g, 0x05u, 0x80u);
            animation = 0x0Cu;
        }
    }
    set_a8(g, animation);
    set_anim(g);
    set_obj8(g, 0x11u, 0x3Eu);
    draw_on_screen(g);
}

ROUTINE(move_password_cursor) {
    uint8_t pad = ram8(g, WRAM_PAD1_PRESSED + 1u);
    set_a8(g, pad);
    if ((pad & 0x08u) != 0u) {
        set_obj8(g, ROW, (uint8_t)(obj8(g, ROW) - 1u));
    }
    if ((pad & 0x04u) != 0u) {
        set_obj8(g, ROW, (uint8_t)(obj8(g, ROW) + 1u));
    }
    set_a8(g, obj8(g, ROW));
    if (obj8(g, ROW) >= 4u) {
        return;
    }
    set_a8(g, pad);
    if ((pad & 0x02u) != 0u) {
        set_obj8(g, COLUMN, (uint8_t)(obj8(g, COLUMN) - 1u));
    }
    if ((pad & 0x01u) != 0u) {
        set_obj8(g, COLUMN, (uint8_t)(obj8(g, COLUMN) + 1u));
    }
}

ROUTINE(clear_password_progress) {
    set_ram8(g, WRAM_PROGRESS_FLAGS, 0u);
    set_ram8(g, WRAM_ARMOUR, 0u);
    set_ram8(g, WRAM_SUB_TANKS, 0u);
    set_ram8(g, WRAM_SUB_TANKS + 1u, 0u);
    set_ram8(g, WRAM_SUB_TANKS + 2u, 0u);
    set_ram8(g, WRAM_SUB_TANKS + 3u, 0u);
    set_ram8(g, WRAM_HEART_TANKS, 0u);
    set_ram8(g, WRAM_MAX_HEALTH, 0x10u);
    uint8_t index = 0x12u;
    do {
        set_ram8(g, WRAM_WEAPON_ENERGY + index, 0u);
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    set_ram8(g, WRAM_OPENING_DONE, 0u);
    set_ram8(g, WRAM_FINAL_STAGE, 0u);
}
