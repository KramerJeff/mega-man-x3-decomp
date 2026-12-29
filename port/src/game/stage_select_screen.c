#include "game/common.h"

#define CURSOR 0x29u
#define BEATEN_COUNT 0x2Cu
#define CURSOR_PAGE 0x0D18u
#define MARKER_PAGE 0x0D58u
#define SCROLL_PAGE 0x1E98u
#define PORTRAIT_PAGE 0x0D98u
#define PART_MODE 0x01u
#define ICON_POSITION_X 0x05u
#define ICON_POSITION_Y 0x08u
#define ICON_ATTR 0x11u
#define ICON_LAYER 0x12u
#define ICON_TILE_BASE 0x16u
#define ICON_TILE_HIGH 0x18u
#define SCROLL_Y 0x08u
#define SCROLL_DIRECTION 0x27u
#define NEAR_X 0x27u
#define NEAR_X_HIGH 0x28u
#define NEAR_Y 0x29u
#define NEAR_Y_HIGH 0x2Au
#define PORTRAIT_DATA 0x31u
#define PORTRAIT_WANTED 0x34u
#define PORTRAIT_SHOWN 0x35u
#define PORTRAIT_GOAL_X 0x36u
#define PORTRAIT_GOAL_Y 0x38u
#define PORTRAIT_SIZE 0x3Au
#define PORTRAIT_SIZE_HIGH 0x3Bu
#define PORTRAIT_SHRINK 0x3Cu
#define PORTRAIT_TIMER 0x3Eu
#define PORTRAIT_FRAME 0x3Fu
#define MAP_SCROLL_DIRECTION 0x1EBFu
#define MAP_SCROLL_STEP 0x1EC1u
#define ROM_DATA_BANK 0x060000u
#define QUEUE_SOURCE 0x10u

static void select_sound(Game *g, uint8_t number) {
    set_a8(g, number);
    sound_queue_centred_long(g);
}

ROUTINE(stage_select_move_cursor) {
    uint8_t pad = ram8(g, WRAM_PAD1_PRESSED + 1u);
    uint8_t cursor = obj8(g, CURSOR);
    set_a8(g, pad);
    if ((pad & 0xD0u) != 0u) {
        g->z = false;
        return;
    }
    if ((pad & 0x0Fu) != 0u) {
        if ((pad & 0x08u) != 0u) {
            cursor = (uint8_t)(cursor - 0x2Du);
            if ((cursor & 0x80u) != 0u) {
                cursor = (uint8_t)(cursor + 0x5Au);
            }
        } else if ((pad & 0x04u) != 0u) {
            cursor = (uint8_t)(cursor + 0x2Du);
            if (cursor >= 0x5Au) {
                cursor = (uint8_t)(cursor - 0x5Au);
            }
        } else if ((pad & 0x02u) != 0u) {
            cursor = (uint8_t)(cursor == 0u || cursor == 0x2Du ? cursor + 0x24u : cursor - 9u);
        } else {
            cursor = (uint8_t)(cursor == 0x24u || cursor == 0x51u ? cursor - 0x24u : cursor + 9u);
        }
        set_obj8(g, CURSOR, cursor);
        select_sound(g, 0x1Cu);
    }
    g->z = true;
}

ROUTINE(count_beaten_stages) {
    int at;
    uint8_t count = 0u;
    for (at = 0x0E; at >= 0; at -= 2) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + (uint32_t)at) & 0x40u) != 0u) {
            count++;
        }
    }
    set_obj8(g, BEATEN_COUNT, count);
    set_a8(g, count);
    g->x = 0xFEu;
    g->y &= 0xFFu;
    g->z = count == 8u;
    g->c = count >= 8u;
}

ROUTINE(stage_select_unused_return_long) {
    (void)g;
}

ROUTINE(stage_select_unused_return) {
    (void)g;
}

ROUTINE(stage_select_unused_return_short) {
    (void)g;
}

ROUTINE(stage_select_queue_picture) {
    uint16_t page = g->dp;
    uint8_t index;
    uint8_t at;
    uint8_t from = 0u;
    uint16_t source;
    g->dp = 0u;
    set_obj8(g, 0x02u, (uint8_t)g->a);
    index = (uint8_t)((g->a & 0x7Fu) * 2u);
    set_obj8(g, QUEUE_SOURCE, rom8(g, STAGE_SELECT_QUEUE_PICTURE_DATA + index));
    set_obj8(g, QUEUE_SOURCE + 1u, rom8(g, STAGE_SELECT_QUEUE_PICTURE_DATA + 1u + index));
    at = obj8(g, WRAM_TILEMAP_QUEUE_SIZE);
    for (;;) {
        uint8_t count;
        source = obj16(g, QUEUE_SOURCE);
        count = mem8(g, ROM_DATA_BANK + source + from);
        if (count == 0u) {
            break;
        }
        set_obj8(g, 0x00u, count);
        set_ram8(g, WRAM_TILEMAP_QUEUE + 3u + at, count);
        from++;
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, 0x80u);
        at++;
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, mem8(g, ROM_DATA_BANK + source + from));
        from++;
        at++;
        set_ram8(g, WRAM_TILEMAP_QUEUE + at, mem8(g, ROM_DATA_BANK + source + from));
        from++;
        at++;
        at++;
        do {
            set_ram8(g, WRAM_TILEMAP_QUEUE + at, mem8(g, ROM_DATA_BANK + source + from));
            from++;
            at++;
            set_obj8(g, 0x00u, (uint8_t)(obj8(g, 0x00u) - 1u));
        } while (obj8(g, 0x00u) != 0u);
    }
    set_obj8(g, WRAM_TILEMAP_QUEUE_SIZE, at);
    g->x = at;
    g->y = from;
    g->dp = page;
}

static void next_part_mode(Game *g) {
    set_a8(g, 2u);
    set_obj8(g, PART_MODE, 2u);
}

ROUTINE(stage_select_cursor) {
    uint16_t page = g->dp;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = CURSOR_PAGE;
    g->x = obj8(g, PART_MODE);
    switch (g->x) {
    case 0u: stage_select_cursor_start(g); break;
    case 2u: stage_select_cursor_run(g); break;
    default: break;
    }
    g->dp = page;
}

static void start_marker(Game *g, uint8_t animation) {
    set_obj8(g, ICON_TILE_HIGH, 0u);
    set_obj8(g, ICON_ATTR, 0x38u);
    set_obj8(g, ICON_TILE_BASE, 0x56u);
    set_a8(g, animation);
    set_anim(g);
    set_obj8(g, ICON_LAYER, 0u);
    next_part_mode(g);
}

ROUTINE(stage_select_cursor_start) {
    start_marker(g, 2u);
}

ROUTINE(stage_select_cursor_run) {
    g->x = ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u);
    set_obj16(g, ICON_POSITION_X, rom16(g, STAGE_SELECT_CURSOR_RUN_DATA + g->x));
    g->a = rom16(g, STAGE_SELECT_CURSOR_RUN_DATA_2 + g->x);
    set_obj16(g, ICON_POSITION_Y, g->a);
    step_anim(g);
    draw_on_screen(g);
}

ROUTINE(stage_select_map_marker) {
    uint16_t page = g->dp;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = MARKER_PAGE;
    if (ram8(g, MAP_SCROLL_DIRECTION) != 0u) {
        g->x = obj8(g, PART_MODE);
        switch (g->x) {
        case 0u: stage_select_map_marker_start(g); break;
        case 2u: stage_select_map_marker_run(g); break;
        default: break;
        }
    }
    g->dp = page;
}

ROUTINE(stage_select_map_marker_start) {
    start_marker(g, 1u);
}

ROUTINE(stage_select_map_marker_run) {
    if (rom8(g, STAGE_SELECT_CHOOSE_DATA + ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u)) != 0x80u) {
        set_obj16(g, OBJ_X, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA + ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u)));
        set_obj16(g, OBJ_Y, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA_2 + ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u)));
        step_anim(g);
        draw_on_screen(g);
    }
}

ROUTINE(stage_select_scroll) {
    uint16_t page = g->dp;
    g->dp = SCROLL_PAGE;
    if (obj8(g, SCROLL_DIRECTION) != 0u) {
        set_obj8(g, PART_MODE, 8u);
    }
    g->x = obj8(g, PART_MODE);
    switch (g->x) {
    case 0u: stage_select_scroll_start(g); break;
    case 2u: stage_select_scroll_idle(g); break;
    case 4u: stage_select_scroll_to_lab(g); break;
    case 6u: stage_select_scroll_to_map(g); break;
    case 8u: stage_select_scroll_hold(g); break;
    default: break;
    }
    g->a = obj16(g, SCROLL_Y) & 0x01FFu;
    set_ram16(g, WRAM_BG1_Y, g->a);
    g->dp = page;
}

ROUTINE(stage_select_scroll_start) {
    set_ram16(g, WRAM_BG1_Y, 0u);
    set_obj16(g, OBJ_X, 0u);
    set_obj16(g, OBJ_Y, 0x0200u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_PROBE_Y, 0u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0u);
    set_obj8(g, OBJ_STATE, 2u);
}

static void set_scroll_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, PART_MODE, mode);
}

ROUTINE(stage_select_scroll_idle) {
    set_a8(g, ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u));
    if ((uint8_t)g->a == 0x3Fu) {
        set_scroll_mode(g, 4u);
    }
}

ROUTINE(stage_select_scroll_to_lab) {
    set_obj8(g, OBJ_PROBE_X, 1u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_PROBE_Y));
    if (ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u) != 0x3Fu) {
        set_obj8(g, OBJ_STATE, 6u);
        return;
    }
    if (obj16(g, OBJ_Y) != 0x0100u) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 2u);
        return;
    }
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
}

ROUTINE(stage_select_scroll_to_map) {
    set_obj8(g, OBJ_PROBE_X, 1u);
    set_obj8(g, OBJ_TERRAIN_TOUCH, obj8(g, OBJ_PROBE_Y));
    if (ram8(g, WRAM_CAMERA_WINDOW_TOP + 1u) == 0x3Fu) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    if (obj16(g, OBJ_Y) != 0x0200u) {
        add_obj16(g, OBJ_Y, 2);
        return;
    }
    set_obj8(g, OBJ_PROBE_X, 0u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_STATE, 2u);
}

ROUTINE(stage_select_scroll_hold) {
    set_obj8(g, OBJ_TERRAIN_TOUCH, 0xFFu);
    if ((obj8(g, OBJ_HEALTH) & 0x80u) != 0u) {
        set_obj16(g, OBJ_Y, 0x0100u);
    } else {
        set_obj16(g, OBJ_Y, 0x0200u);
    }
}

ROUTINE(stage_select_scroll_nothing) {
    (void)g;
}

ROUTINE(stage_select_portrait) {
    uint16_t page = g->dp;
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    g->dp = PORTRAIT_PAGE;
    set_a8(g, ram8(g, MAP_SCROLL_STEP));
    if ((uint8_t)g->a != 0u) {
        set_a8(g, 2u);
        set_obj8(g, PART_MODE, 2u);
    } else {
        g->x = obj8(g, PART_MODE);
        switch (g->x) {
        case 0u: stage_select_portrait_start(g); break;
        case 2u: stage_select_portrait_wait(g); break;
        case 4u: stage_select_portrait_grow(g); break;
        case 6u: stage_select_portrait_hold(g); break;
        default: break;
        }
        stage_select_portrait_draw(g);
    }
    g->dp = page;
}

static void set_portrait_mode(Game *g, uint8_t mode) {
    set_a8(g, mode);
    set_obj8(g, PART_MODE, mode);
}

ROUTINE(stage_select_portrait_start) {
    set_obj8(g, ICON_TILE_HIGH, 0u);
    set_obj8(g, ICON_ATTR, 0x3Bu);
    set_obj8(g, ICON_LAYER, 0u);
    set_obj8(g, PORTRAIT_TIMER, 0u);
    set_obj16(g, PORTRAIT_DATA, (uint16_t)STAGE_SELECT_PORTRAIT_START_DATA);
    set_obj16(g, PORTRAIT_SIZE, 0x7FFFu);
    g->a = 0x7FFFu;
    set_obj8(g, ICON_TILE_BASE, 0x57u);
    set_obj8(g, PORTRAIT_FRAME, 0u);
    set_obj8(g, PORTRAIT_TIMER, 2u);
    set_obj8(g, PORTRAIT_SHOWN, obj8(g, PORTRAIT_WANTED));
    set_portrait_mode(g, 2u);
}

ROUTINE(stage_select_portrait_wait) {
    if (obj8(g, 0x34u) == obj8(g, 0x35u) && obj8(g, 0x3Eu) < 0x10u) {
        add_obj8(g, 0x3Eu, 1);
        return;
    }
    set_obj8(g, 0x3Eu, 0u);
    if ((rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x34u)) & 0x80u) != 0u) {
        return;
    }
    set_obj8(g, 0x35u, obj8(g, 0x34u));
    set_ram8(g, 0u, rom8(g, STAGE_SELECT_PORTRAIT_WAIT_DATA + (uint8_t)(rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x34u)) - 1u)));
    start_anim(g, rom8(g, STAGE_SELECT_PORTRAIT_WAIT_DATA + (uint8_t)(rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x34u)) - 1u)));
    uint16_t index = (ram8(g, 0u) << 5) + 0x001Eu;
    uint16_t index_2 = 0x001Eu;
    do {
        set_ram16(g, 0x04A0u + index_2, rom16(g, STAGE_SELECT_PORTRAIT_WAIT_PALETTE + index));
        index = index - 2u;
        index_2 = index_2 - 2u;
    } while ((index_2 & 0x8000u) == 0u);
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    set_obj16(g, 0x36u, 0x0030u);
    set_ram16(g, 2u, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA_2 + obj8(g, 0x34u)));
    set_ram16(g, 0u, rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA + obj8(g, 0x34u)));
    if (rom16(g, STAGE_SELECT_MAP_MARKER_RUN_DATA + obj8(g, 0x34u)) < 0x0080u) {
        set_obj16(g, 0x36u, 0x00D0u);
    }
    set_obj16(g, 0x38u, 0x0070u);
    reg_write16(g, 0x7F83u, 0x0070u - ram16(g, 2u));
    reg_write16(g, 0x7F80u, obj16(g, 0x36u) - ram16(g, 0u));
    reg_write8(g, 0x7F82u, 0u);
    reg_write8(g, 0x7F85u, 0u);
    set_a8(g, 2u);
    g->y = 0x0015u;
    cx4_run(g);
    uint16_t value_2 = reg_read16(g, 0x7F80u);
    uint16_t value = value_2 << 1;
    set_ram16(g, 4u, value);
    reg_write16(g, 0x7F86u, (value_2 << 2) + ram16(g, 4u));
    reg_write16(g, 0x7F80u, obj16(g, 0x36u) - ram16(g, 0u));
    reg_write16(g, 0x7F83u, ram16(g, 2u) - obj16(g, 0x38u));
    reg_write8(g, 0x7F82u, 0u);
    reg_write8(g, 0x7F85u, 0u);
    reg_write8(g, 0x7F88u, 0u);
    set_a8(g, 2u);
    g->y = 0x000Du;
    cx4_run(g);
    set_obj16(g, OBJ_X_SPEED, reg_read16(g, 0x7F89u));
    set_obj16(g, OBJ_Y_SPEED, reg_read16(g, 0x7F8Cu));
    set_obj16(g, OBJ_X, ram16(g, 0u));
    set_obj16(g, OBJ_Y, ram16(g, 2u));
    set_obj16(g, 0x3Cu, 0x0740u);
    set_obj16(g, 0x3Au, 0x7FFFu);
    set_obj8(g, 0x35u, obj8(g, 0x34u));
    set_obj8(g, 0x3Eu, 6u);
    set_obj8(g, OBJ_STATE, 4u);
}

static void forget_portrait(Game *g) {
    set_obj8(g, PORTRAIT_SIZE, 2u);
    set_obj8(g, PORTRAIT_SIZE_HIGH, 0x10u);
    set_obj8(g, PORTRAIT_FRAME, 0u);
    set_portrait_mode(g, 2u);
}

static void count_portrait_down(Game *g) {
    set_a8(g, (uint8_t)(obj8(g, PORTRAIT_TIMER) - 1u));
    set_obj8(g, PORTRAIT_TIMER, (uint8_t)g->a);
}

ROUTINE(stage_select_portrait_grow) {
    if (obj8(g, PORTRAIT_TIMER) != 0u) {
        count_portrait_down(g);
    } else {
        move_object(g);
        draw_on_screen(g);
    }
    set_a8(g, obj8(g, PORTRAIT_WANTED));
    if ((uint8_t)g->a != obj8(g, PORTRAIT_SHOWN)) {
        forget_portrait(g);
        return;
    }
    if (obj8(g, PORTRAIT_FRAME) == 0u) {
        uint16_t size = (uint16_t)(obj16(g, PORTRAIT_SIZE) - obj16(g, PORTRAIT_SHRINK));
        if (size < 0x1002u) {
            size = 0x1002u;
        }
        set_obj16(g, PORTRAIT_SIZE, size);
        g->a = size;
    }
    step_anim(g);
    set_obj8(g, NEAR_X_HIGH, 0u);
    set_obj8(g, NEAR_Y_HIGH, 0u);
    set_obj8(g, NEAR_X, 4u);
    set_obj8(g, NEAR_Y, 1u);
    stage_select_portrait_arrived(g);
    if (!g->z) {
        return;
    }
    set_obj16(g, ICON_POSITION_X, obj16(g, PORTRAIT_GOAL_X));
    set_obj16(g, ICON_POSITION_Y, obj16(g, PORTRAIT_GOAL_Y));
    set_obj16(g, PORTRAIT_SIZE, 0x1002u);
    g->a = 0x1002u;
    set_obj8(g, PORTRAIT_TIMER, 6u);
    set_portrait_mode(g, 6u);
}

ROUTINE(stage_select_portrait_hold) {
    uint8_t wanted;
    if (obj8(g, PORTRAIT_TIMER) != 0u) {
        count_portrait_down(g);
    }
    wanted = obj8(g, PORTRAIT_WANTED);
    set_a8(g, wanted);
    if (wanted != obj8(g, PORTRAIT_SHOWN)) {
        if ((wanted & 0x80u) != 0u) {
            return;
        }
        forget_portrait(g);
    }
    draw_on_screen(g);
}

static uint16_t distance(uint16_t from, uint16_t to) {
    uint16_t away = (uint16_t)(from - to);
    return (away & 0x8000u) != 0u ? (uint16_t)(0u - away) : away;
}

ROUTINE(stage_select_portrait_arrived) {
    g->a = distance(obj16(g, ICON_POSITION_X), obj16(g, PORTRAIT_GOAL_X));
    if (g->a >= obj16(g, NEAR_X)) {
        g->z = false;
        return;
    }
    g->a = distance(obj16(g, ICON_POSITION_Y), obj16(g, PORTRAIT_GOAL_Y));
    g->z = g->a < obj16(g, NEAR_Y);
}

ROUTINE(stage_select_portrait_nothing) {
    (void)g;
}

ROUTINE(stage_select_portrait_draw) {
    load_frame_tiles_cx4(g);
    reg_write16(g, 0x7F81u, 0u);
    reg_write16(g, 0x7F84u, 0u);
    reg_write16(g, 0x7F87u, 0u);
    reg_write16(g, 0x7F8Au, 0u);
    reg_write16(g, 0x7F8Du, 0u);
    reg_write8(g, 0x7F91u, 0u);
    reg_write8(g, 0x7F94u, 0u);
    reg_write8(g, 0x7F97u, 0u);
    reg_write8(g, 0x7F80u, 0u);
    reg_write8(g, 0x7F83u, 0x20u);
    reg_write8(g, 0x7F86u, 0x18u);
    reg_write8(g, 0x7F89u, 0x40u);
    reg_write8(g, 0x7F8Cu, 0x30u);
    reg_write8(g, 0x7F8Fu, obj8(g, 0x3Au));
    reg_write8(g, 0x7F92u, obj8(g, 0x3Au));
    reg_write8(g, 0x7F90u, obj8(g, 0x3Bu));
    reg_write8(g, 0x7F93u, obj8(g, 0x3Bu));
    reg_write8(g, 0x7F96u, 0x10u);
    reg_write8(g, 0x7F95u, rom8(g, STAGE_SELECT_PORTRAIT_DRAW_DATA + obj8(g, 0x3Fu)));
    set_a8(g, 3u);
    g->x = 1u;
    g->y = 0u;
    cx4_load_and_run(g);
    set_a8(g, obj8(g, 0x3Fu));
    copy_cx4_picture(g);
    if ((uint8_t)(obj8(g, 0x3Fu) + 1u) != 3u) {
        add_obj8(g, 0x3Fu, 1);
        return;
    }
    set_obj8(g, 0x3Fu, 0u);
    g->x = 0u;
    load_boss_tiles(g);
}

ROUTINE(stage_select_item_list) {
    if ((ram8(g, WRAM_ARMOUR) & 1u) != 0u) {
        uint16_t own_page = g->dp;
        g->dp = 0x0DD8u;
        switch (obj8(g, OBJ_STATE)) {
        case 0u: stage_select_item_list_start(g); break;
        case 2u: stage_select_item_list_wait(g); break;
        case 4u: stage_select_item_list_clear(g); break;
        case 6u: stage_select_item_list_print(g); break;
        default: break;
        }
        g->dp = own_page;
    }
}

ROUTINE(stage_select_item_list_start) {
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, 0x37u, 0xFFu);
    set_obj8(g, OBJ_STATE, 2u);
    set_ram16(g, WRAM_PALETTE + 2u, 0x7FFFu);
    set_ram16(g, WRAM_PALETTE + 4u, 0x6318u);
    set_ram16(g, WRAM_PALETTE + 6u, 0x4210u);
    set_ram8(g, WRAM_PALETTE_DIRTY, 1u);
}

ROUTINE(stage_select_item_list_wait) {
    if (obj8(g, 0x36u) == obj8(g, 0x37u)) {
        if (obj8(g, 0x38u) != 0u) {
            add_obj8(g, 0x39u, -1);
            if (obj8(g, 0x39u) == 0u) {
                set_obj8(g, OBJ_STATE, 6u);
            }
        }
        return;
    }
    set_obj8(g, 0x37u, obj8(g, 0x36u));
    set_obj8(g, 0x38u, 0u);
    set_obj8(g, 0x39u, 0u);
    set_obj8(g, OBJ_HEALTH, 3u);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(stage_select_item_list_clear) {
    set_ram8(g, WRAM_MESSAGE_FLAGS, ram8(g, WRAM_MESSAGE_FLAGS) | 0x40u);
    set_near8(g, 0x0030u + OBJ_INVULNERABLE, 0u);
    uint16_t own_page = g->dp;
    uint8_t health = obj8(g, OBJ_HEALTH);
    g->dp = 0u;
    uint8_t value = health + 0x44u;
    set_a8(g, value);
    draw_text_long(g);
    g->dp = own_page;
    add_obj8(g, OBJ_HEALTH, -1);
    if ((obj8(g, OBJ_HEALTH) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 6u);
    }
}

ROUTINE(stage_select_item_list_print) {
    if (ram8(g, WRAM_BACK_LAYER_LAST_Y + 5u) == 0u) {
        if (obj8(g, 0x36u) == obj8(g, 0x37u)) {
            if ((rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u)) & 0x80u) == 0u) {
                set_ram8(g, WRAM_MESSAGE_FLAGS, ram8(g, WRAM_MESSAGE_FLAGS) | 0x40u);
                if (obj8(g, 0x38u) == 2u) {
                    set_a8(g, rom8(g, STAGE_SELECT_ITEM_LIST_PRINT_DATA_3 + (uint8_t)(((rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u)) << 1) + rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u))) - 3u)));
                    g->x = obj8(g, 0x36u);
                    stage_select_pick_capsule_text(g);
                    set_a8(g, (uint8_t)g->a | 0x80u);
                    start_message(g);
                    set_obj8(g, 0x38u, 0u);
                    set_obj8(g, 0x39u, 0u);
                } else if (obj8(g, 0x38u) == 1u) {
                    set_a8(g, rom8(g, STAGE_SELECT_ITEM_LIST_PRINT_DATA_2 + (uint8_t)(((rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u)) << 1) + rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u))) - 3u)));
                    g->x = obj8(g, 0x36u);
                    stage_select_pick_tank_or_ride_text(g);
                    set_a8(g, (uint8_t)g->a | 0x80u);
                    start_message(g);
                    add_obj8(g, 0x38u, 1);
                    set_obj8(g, 0x39u, 0x10u);
                } else {
                    set_a8(g, rom8(g, STAGE_SELECT_ITEM_LIST_PRINT_DATA + (uint8_t)(((rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u)) << 1) + rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u))) - 3u)));
                    g->x = obj8(g, 0x36u);
                    stage_select_pick_heart_tank_text(g);
                    set_a8(g, (uint8_t)g->a | 0x80u);
                    start_message(g);
                    stage_select_item_list_after_line(g);
                    add_obj8(g, 0x38u, 1);
                    set_obj8(g, 0x39u, 0x10u);
                }
                set_obj8(g, OBJ_STATE, 2u);
                return;
            }
            if (rom8(g, STAGE_SELECT_CHOOSE_DATA + obj8(g, 0x36u)) == 0xFFu) {
                set_obj8(g, OBJ_STATE, 2u);
            }
        } else {
            set_obj8(g, 0x37u, obj8(g, 0x36u));
            set_obj8(g, 0x38u, 0u);
            set_obj8(g, 0x39u, 0u);
            set_obj8(g, OBJ_HEALTH, 3u);
            set_obj8(g, OBJ_STATE, 4u);
        }
    }
    set_ram8(g, WRAM_MESSAGE_FLAGS, ram8(g, WRAM_MESSAGE_FLAGS) & 0xBFu);
    stage_select_item_list_after_done(g);
}

ROUTINE(stage_select_item_list_after_line) {
    (void)g;
}

ROUTINE(stage_select_item_list_after_done) {
    (void)g;
}

ROUTINE(stage_select_pick_heart_tank_text) {
    bool flag = false;
    if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 8u) {
        flag = (ram8(g, WRAM_HEART_TANKS) & 0x80u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 7u) {
        flag = (ram8(g, WRAM_HEART_TANKS) & 0x40u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 6u) {
        flag = (ram8(g, WRAM_HEART_TANKS) & 0x20u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 5u) {
        flag = (ram8(g, WRAM_HEART_TANKS) & 0x10u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 4u) {
        flag = (ram8(g, WRAM_HEART_TANKS) & 8u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 3u) {
        flag = (ram8(g, WRAM_HEART_TANKS) & 4u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 2u) {
        flag = (ram8(g, WRAM_HEART_TANKS) & 2u) == 0u;
    } else {
        flag = (ram8(g, WRAM_HEART_TANKS) & 1u) == 0u;
    }
    if (!flag) {
        return;
    }
    set_a8(g, (uint8_t)g->a + 1u);
}

ROUTINE(stage_select_pick_tank_or_ride_text) {
    bool flag = false;
    if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 8u) {
        flag = (ram8(g, WRAM_ARMOUR) & 0x80u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 7u) {
        flag = (ram8(g, WRAM_ARMOUR) & 0x40u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 6u) {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 4u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 5u) {
        flag = (ram8(g, WRAM_ARMOUR) & 0x20u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 4u) {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 2u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 3u) {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 8u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 2u) {
        flag = (ram8(g, WRAM_ARMOUR) & 0x10u) == 0u;
    } else {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 1u) == 0u;
    }
    if (!flag) {
        return;
    }
    set_a8(g, (uint8_t)g->a + 1u);
}

ROUTINE(stage_select_pick_capsule_text) {
    bool flag = false;
    if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 8u) {
        flag = (ram8(g, WRAM_ARMOUR) & 2u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 7u) {
        flag = (ram8(g, WRAM_ARMOUR) & 1u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 6u) {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x40u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 5u) {
        flag = (ram8(g, WRAM_ARMOUR) & 4u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 4u) {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x80u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 3u) {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x20u) == 0u;
    } else if (rom8(g, STAGE_SELECT_CHOOSE_DATA + g->x) == 2u) {
        flag = (ram8(g, WRAM_ARMOUR) & 8u) == 0u;
    } else {
        flag = (ram8(g, WRAM_RIDE_ARMOURS_AND_CHIPS) & 0x10u) == 0u;
    }
    if (!flag) {
        return;
    }
    set_a8(g, (uint8_t)g->a + 1u);
}

ROUTINE(spawn_lab_reveal_explosion) {
    find_effect_slot(g);
    uint16_t slot = g->x;
    if (g->z) {
        set_near8(g, slot + OBJ_STATE, 2u);
        set_near8(g, slot + OBJ_SUB_STATE, 0u);
        set_near8(g, slot + OBJ_STEP, 0u);
        set_near8(g, slot, near8(g, slot) + 1u);
        set_near8(g, slot + OBJ_TYPE, 0x10u);
        set_near8(g, slot + OBJ_TILE_BASE, 0u);
        set_near8(g, slot + OBJ_ATTR, 0x34u);
        set_near8(g, slot + OBJ_PARAM, 0x0Du);
        set_near8(g, slot + OBJ_SPRITE_SET, 0x17u);
        set_near8(g, slot + OBJ_LAYER, 2u);
        set_near8(g, slot + OBJ_X + 1u, 0u);
        set_near8(g, slot + OBJ_Y + 1u, 0u);
        random(g);
        set_near8(g, slot + OBJ_X, ((uint8_t)g->a & 0x1Fu) + 0x68u);
        random(g);
        set_near8(g, slot + OBJ_Y, ((uint8_t)g->a & 0x1Fu) + 0x60u);
        uint16_t own_page = g->dp;
        g->dp = slot;
        g->a = (high_byte(slot) << 8) | 0u;
        set_anim(g);
        g->dp = own_page;
    }
}
