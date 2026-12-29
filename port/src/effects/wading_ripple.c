#include "effects/water_common.h"

#define RIPPLE_LAST_STATE OBJ_X_ACCEL

ROUTINE(spawn_wading_splash) {
    find_effect_slot(g);
    if (g->z) {
        uint16_t slot = g->x;
        count_slot(g, slot, 0x0Cu);
        set_slot8(g, slot, OBJ_PARAM, 0x83u);
        set_slot16(g, slot, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x10u));
        random(g);
        set_ram16(g, 0x0000u, g->a & 0x0Fu);
        set_slot16(g, slot, 5u, (uint16_t)(obj16(g, OBJ_X) - 8u + ram16(g, 0x0000u)));
    }
    narrow_index(g);
}

static void show_ripple(Game *g) {
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x40u) ? 0x65u : 0x25u);
    draw_on_screen(g);
}

static void change_ripple(Game *g, uint8_t kind, uint8_t anim) {
    set_obj8(g, OBJ_SUB_STATE, kind);
    add_obj8(g, OBJ_STEP, 1);
    start_anim(g, anim);
}

static void wade(Game *g) {
    uint8_t state = ram8(g, WRAM_PLAYER_SUB_STATE);
    uint8_t last = obj8(g, RIPPLE_LAST_STATE);
    if (state == 4u || state == 2u || state == 0x14u) {
        if (last == state) {
            if (!(ram8(g, WRAM_FRAME_COUNTER) & 3u)) {
                spawn_wading_splash(g);
            }
            step_anim(g);
        } else {
            change_ripple(g, 2u, 3u);
        }
    } else if (state != 0u) {
        return;
    } else if (last != 0u) {
        change_ripple(g, 4u, 5u);
    } else if (obj8(g, OBJ_SUB_STATE) == 4u) {
        if (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STEP, 0u);
        }
        step_anim(g);
    } else {
        g->x = obj8(g, OBJ_STEP);
        if (g->x != 0u) {
            step_anim(g);
        } else {
            change_ripple(g, 0u, 4u);
        }
    }
    show_ripple(g);
}

ROUTINE(update_wading_ripple) {
    if (obj8(g, OBJ_STATE) == 0u) {
        list_same_effects(g);
        if ((uint8_t)g->y != 0u) {
            remove_object(g);
            return;
        }
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 41u));
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, RIPPLE_LAST_STATE, 0xFFu);
        set_obj8(g, OBJ_SPRITE_SET, 0x2Bu);
        start_anim(g, 3u);
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, (uint16_t)((ram16(g, WRAM_PLAYER_Y) + 8u) & 0xFFF0u));
    uint16_t probe = obj16(g, OBJ_PROBE_X);
    set_obj16(g, OBJ_PROBE_X, 0x0800u);
    probe_terrain_long(g);
    g->x = g->a & 0xFFu;
    set_obj16(g, OBJ_PROBE_X, probe);
    if (g->x == WATER_TILE) {
        wade(g);
    }
    set_obj8(g, RIPPLE_LAST_STATE, ram8(g, WRAM_PLAYER_SUB_STATE));
}
