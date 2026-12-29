#ifndef STAGE_OBJECTS_COMMON_H

#define STAGE_OBJECTS_COMMON_H

#include "../effects/common.h"

static inline bool negative16(uint32_t value) {
    return (value & 0x8000u) != 0u;
}

static inline void remove_if_far(Game *g) {
    check_far_off_screen(g);
    if (g->c) {
        remove_and_respawn(g);
    }
}

static inline void hide_back_layer(Game *g) {
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) & (uint8_t)~0x02u);
}

static inline void show_back_layer(Game *g) {
    set_ram8(g, WRAM_MAIN_LAYERS, ram8(g, WRAM_MAIN_LAYERS) | 0x02u);
}

static inline void redraw_back_from(Game *g, uint16_t y) {
    set_obj8(g, OBJ_STEP, 2u);
    set_ram16(g, WRAM_BACK_LAYER_X, 0u);
    set_ram16(g, WRAM_BACK_LAYER_Y, y);
    hide_back_layer(g);
    back_layer_start_scroll_in_long(g);
}

static inline void redraw_back_second(Game *g) {
    if (ram8(g, WRAM_BACK_LAYER_BUSY) == 0u) {
        set_obj8(g, OBJ_STEP, 4u);
        set_ram8(g, WRAM_BACK_LAYER_X, 0u);
        set_ram8(g, WRAM_BACK_LAYER_X + 1u, 1u);
        back_layer_start_scroll_in_long(g);
    }
}

static inline void show_redrawn_back(Game *g, uint8_t sub_state) {
    if (ram8(g, WRAM_BACK_LAYER_BUSY) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, sub_state);
        show_back_layer(g);
        back_layer_hold(g);
    }
}

static inline bool start_back_fade(Game *g) {
    g->x = obj8(g, OBJ_STEP);
    if (g->x != 0u) {
        add_obj8(g, OBJ_X + 1u, -1);
        if (obj8(g, OBJ_X + 1u) == 0u) {
            show_back_layer(g);
            set_obj8(g, OBJ_SUB_STATE, 6u);
        }
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    set_obj8(g, OBJ_X + 1u, 0x14u);
    hide_back_layer(g);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
    set_ram8(g, 0x1EAAu, 0u);
    return true;
}

static inline void find_back_zone(Game *g, uint32_t table, uint8_t edges, uint16_t position) {
    g->x = 0u;
    g->y = edges;
    while (position >= table16(g, table, g->x)) {
        g->x = (uint8_t)(g->x + 2u);
        g->y = (uint8_t)(g->y - 1u);
        if (g->y == 0u) {
            break;
        }
    }
}

static inline void change_back_zone(Game *g) {
    set_obj8(g, OBJ_X_SUB, (uint8_t)g->x);
    if (g->x != obj8(g, OBJ_X)) {
        set_obj8(g, OBJ_SUB_STATE, (uint8_t)g->x);
        set_obj8(g, OBJ_STEP, 0u);
    }
}

static inline bool set_up_back_switch(Game *g, uint8_t zone) {
    g->x = obj8(g, OBJ_STATE);
    if (g->x == 0u) {
        list_same_small_objects(g);
        if ((uint8_t)g->y != 0u) {
            remove_and_respawn(g);
            return false;
        }
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        set_obj8(g, OBJ_X_SUB, zone);
    }
    return true;
}

#endif
