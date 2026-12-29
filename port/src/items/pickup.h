#ifndef MMX3_ITEMS_PICKUP_H
#define MMX3_ITEMS_PICKUP_H

#include "common.h"

#define ITEM_LIFE OBJ_DAMAGE
#define ITEM_BLINK OBJ_HEALTH
#define ITEM_AMOUNT OBJ_HEALTH
#define ITEM_HELD OBJ_WEAKNESS
#define ITEM_PLAYER 0x09D8u

static inline void freeze_world(Game *g, uint8_t value) {
    set_ram8(g, WRAM_FREEZE_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMY_SHOTS, value);
    set_ram8(g, WRAM_FREEZE_ENEMIES, value);
    set_ram8(g, WRAM_FREEZE_ITEMS, value);
    set_ram8(g, WRAM_FREEZE_EFFECTS, value);
    set_ram8(g, WRAM_FREEZE_SMALL_OBJECTS, value);
    set_ram8(g, WRAM_FREEZE_CAMERA, value);
}

static inline void start_collecting(Game *g) {
    freeze_world(g, 1u);
    set_ram8(g, WRAM_PLAYER_VISIBLE, 1u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
}

static inline void stop_collecting(Game *g) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) & 0x7Fu);
    player_resume(g);
}

static inline bool is_player_alive(const Game *g) {
    return (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u;
}

static inline void stop_rising(Game *g) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

static inline bool begin_pop_up(Game *g, uint16_t speed) {
    if (obj8(g, OBJ_STEP) != 0u) {
        return false;
    }
    add_obj8(g, OBJ_STEP, 1);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, speed);
    set_obj8(g, OBJ_Y_ACCEL, 0x37u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    return true;
}

static inline bool is_still_rising(Game *g) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x08u) == 0u) {
        move_brake_both(g);
        draw_on_screen(g);
        if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
            return true;
        }
    }
    stop_rising(g);
    return false;
}

static inline bool has_touched_floor(Game *g) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) == 0u) {
        return false;
    }
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    return true;
}

static inline void start_life_timer(Game *g) {
    if ((obj8(g, ITEM_LIFE) & 0x80u) != 0u) {
        set_obj8(g, ITEM_LIFE, 0xF0u);
    }
    set_obj8(g, ITEM_BLINK, 0u);
}

static inline void fall_faster(Game *g) {
    move_brake_both(g);
    if (is_below(obj16(g, OBJ_Y_SPEED), 0xFB00u)) {
        set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    }
}

static inline void draw_while_it_lasts(Game *g) {
    if (obj8(g, ITEM_LIFE) >= 0x3Cu || (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_on_screen(g);
    }
}

static inline bool is_on_floor(Game *g) {
    item_collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x04u) != 0u) {
        return true;
    }
    stop_rising(g);
    return false;
}

static inline bool age_on_floor(Game *g, bool lasts_for_ever) {
    if (obj8(g, ITEM_HELD) == 0u && !lasts_for_ever) {
        if (obj8(g, ITEM_LIFE) < 0x3Cu) {
            add_obj8(g, ITEM_BLINK, -1);
        }
        add_obj8(g, ITEM_LIFE, -1);
        if (obj8(g, ITEM_LIFE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return false;
        }
        if ((obj8(g, ITEM_BLINK) & 1u) != 0u) {
            return true;
        }
    }
    draw_on_screen(g);
    return true;
}

static inline void start_dropped_item(Game *g, uint8_t palette) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, ITEM_HELD, 0u);
    set_obj8(g, ITEM_LIFE, 0xFFu);
    uint8_t attr = (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | palette);
    set_obj8(g, OBJ_ATTR, attr);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, attr);
}

static inline bool is_dropped_item_gone(Game *g) {
    check_far_off_screen(g);
    if (!g->c) {
        return false;
    }
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        remove_and_respawn(g);
    } else {
        set_obj8(g, OBJ_STATE, 4u);
    }
    return true;
}

static inline uint16_t dropped_pop_speed(const Game *g) {
    return (obj8(g, OBJ_PARAM) & 0x80u) != 0u ? 0u : 0x02F5u;
}

#endif
