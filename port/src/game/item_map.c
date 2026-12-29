#include "effects/common.h"

ROUTINE(load_item_map) {
    uint16_t slot = g->x;
    uint8_t message_flags = ram8(g, WRAM_MESSAGE_FLAGS + 1u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, message_flags & 0xEFu);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint16_t own_page = 0u;
    uint16_t value = 0u;
    if ((message_flags & 0x10u) == 0u) {
        if (ram8(g, WRAM_STAGE) == 0u) {
            index_2 = ram8(g, WRAM_STAGE);
        } else if (ram8(g, WRAM_SECTION_DATA) != 0u) {
            index_2 = ram8(g, WRAM_STAGE);
        } else {
            index = ram8(g, WRAM_STAGE);
            set_ram8(g, WRAM_DRAW_COUNTS + 10u, rom8(g, LOAD_ITEM_MAP_DATA + index));
            if (rom8(g, LOAD_ITEM_MAP_DATA + index) != 0u) {
                set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
                own_page = g->dp;
                g->dp = 0u;
                start_load_graphics_set_long(g);
                g->dp = own_page;
                if (ram8(g, WRAM_STAGE) != 1u) {
                    set_ram16(g, WRAM_BG3_X, 0u);
                    value = ram8(g, WRAM_STAGE);
                } else {
                    set_ram16(g, WRAM_BG3_X, 0xFFF8u);
                    value = 0xFFF8u;
                }
                g->a = value;
                g->x = (uint8_t)slot;
                g->y = 0x0156u;
                load_palette_set(g);
                g->c = false;
                return;
            }
            index_2 = index;
        }
        g->x = (uint8_t)g->x;
        g->y = index_2;
        g->c = true;
        return;
    }
    index = ram8(g, WRAM_STAGE);
    set_ram8(g, WRAM_DRAW_COUNTS + 10u, rom8(g, LOAD_ITEM_MAP_DATA + index));
    if (rom8(g, LOAD_ITEM_MAP_DATA + index) == 0u) {
        index_2 = index;
        g->x = (uint8_t)g->x;
        g->y = index_2;
        g->c = true;
        return;
    }
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & 0xFBu);
    own_page = g->dp;
    g->dp = 0u;
    start_load_graphics_set_long(g);
    g->dp = own_page;
    if (ram8(g, WRAM_STAGE) != 1u) {
        set_ram16(g, WRAM_BG3_X, 0u);
        value = ram8(g, WRAM_STAGE);
    } else {
        set_ram16(g, WRAM_BG3_X, 0xFFF8u);
        value = 0xFFF8u;
    }
    g->a = value;
    g->x = (uint8_t)slot;
    g->y = 0x0156u;
    load_palette_set(g);
    g->c = false;
}

ROUTINE(start_zero_scene) {
    set_ram8(g, WRAM_VEHICLE_STATE, (uint8_t)g->a);
    add_ram8(g, WRAM_VEHICLE_ACTIVE, -1);
    set_ram8(g, WRAM_VEHICLE_TYPE, 1u);
    set_ram8(g, WRAM_VEHICLE_SUB_STATE, 0u);
    set_ram8(g, WRAM_VEHICLE_STEP, 0u);
    g->x = (uint8_t)g->x;
    g->y = (uint8_t)g->y;
}

ROUTINE(radar_restore_graphics) {
    uint16_t slot = g->x;
    uint8_t stage = ram8(g, WRAM_STAGE);
    if (rom8(g, LOAD_STAGE_DATA_2 + stage) != 0u) {
        set_ram8(g, WRAM_DRAW_COUNTS + 10u, rom8(g, LOAD_STAGE_DATA_2 + stage));
        uint16_t own_page = g->dp;
        g->dp = 0u;
        start_load_graphics_set_long(g);
        g->dp = own_page;
    }
    g->x = (uint8_t)slot;
    g->y = stage;
}

ROUTINE(queue_same_weapon_tiles) {
    if (ram8(g, WRAM_PLAYER_WEAPON) == 0u) {
        queue_player_tiles(g);
        return;
    }
    g->y = (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x7Eu);
    queue_uploads_long(g);
    queue_player_tiles(g);
}

ROUTINE(queue_weapon_tiles) {
    if (ram8(g, WRAM_PLAYER_WEAPON) == 0u) {
        queue_player_tiles(g);
        return;
    }
    g->y = (uint8_t)(ram8(g, WRAM_PLAYER_WEAPON) + 0x3Eu);
    queue_uploads_long(g);
    queue_player_tiles(g);
}

ROUTINE(queue_player_tiles) {
    if (ram8(g, WRAM_PLAYER_CHARACTER) == 0u) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x2Cu) {
            g->y = 0x005Eu;
            queue_uploads_long(g);
        }
    } else {
        g->y = 0x005Cu;
        queue_uploads_long(g);
    }
    if ((ram8(g, WRAM_SCENE_VARS + 10u) & 8u) != 0u) {
        g->y = 0x0060u;
        queue_uploads_long(g);
    }
}

ROUTINE(list_pickup_items) {
    uint16_t count = 0u;
    for (uint16_t slot = 0x1518u; slot < 0x1818u; slot = (uint16_t)(slot + 0x30u)) {
        if (ram16(g, slot + OBJ_ACTIVE) == 0u) {
            continue;
        }
        uint8_t type = ram8(g, slot + OBJ_TYPE);
        if (type != 0u && type != 3u && (type < 6u || type == 0x0Bu)) {
            set_ram16(g, count, slot);
            count = (uint16_t)(count + 2u);
        }
    }
    g->x = 0x18u;
    g->y = count & 0xFFu;
}
