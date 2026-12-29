#include "effects/water_common.h"

#define SPLASH_LOW 0x01u
#define SPLASH_FLIES 0x02u
#define SPLASH_KEEPS_SPEED 0x40u
#define SPLASH_SLOW 0x80u
#define FASTEST_RISE 0x0200u

static void show_or_remove(Game *g) {
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        remove_object(g);
    }
}

static void limit_flight(Game *g) {
    int8_t room = (int8_t)((FASTEST_RISE >> 8) - obj8(g, OBJ_Y_SPEED + 1u));
    if (room < 0) {
        set_obj16(g, OBJ_Y_SPEED, FASTEST_RISE);
    }
    if (room <= 0) {
        set_obj8(g, OBJ_Y_ACCEL, 0u);
    }
    if ((obj16(g, OBJ_X_SPEED) & 0xFFF0u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
    }
}

static void fly(Game *g) {
    move_brake_both_signed(g);
    limit_flight(g);
    get_water_tile_at_splash(g);
    uint8_t tile = (uint8_t)g->a;
    if (tile != WATER_SURFACE_TILE && tile != WATER_TILE) {
        uint16_t level = ram16(g, WRAM_WATER_LEVEL);
        if (level == 0u || level >= obj16(g, OBJ_Y)) {
            remove_object(g);
            return;
        }
    }
    show_or_remove(g);
}

static void start_splash(Game *g) {
    uint8_t kind = obj8(g, OBJ_PARAM);
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, WRAM_SPRITE_SET_TILE + 24u));
    set_obj8(g, OBJ_ATTR, ram8(g, WRAM_SPRITE_SET_ATTR + 24u));
    set_obj8(g, OBJ_SPRITE_SET, 0x1Au);
    start_anim(g, kind & 0x0Fu);
    set_obj8(g, OBJ_LAYER, 0u);
    if ((kind & SPLASH_FLIES) == 0u || (kind & SPLASH_KEEPS_SPEED) != 0u) {
        return;
    }
    uint16_t speed = (kind & SPLASH_LOW) != 0u ? 0x0140u : 0x0200u;
    set_obj16(g, OBJ_Y_SPEED, (kind & SPLASH_SLOW) != 0u ? 0x00C0u : speed);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0u);
}

ROUTINE(update_water_splash) {
    bool flies = (obj8(g, OBJ_PARAM) & SPLASH_FLIES) != 0u;
    bool is_new = obj8(g, OBJ_STATE) == 0u;
    if (is_new) {
        start_splash(g);
    }
    if (!is_new || !flies) {
        step_anim(g);
    }
    if (flies) {
        fly(g);
        return;
    }
    if (ram16(g, WRAM_WATER_LEVEL) != 0u) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_WATER_LEVEL));
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_ANIM_FLAGS, 0u);
        remove_object(g);
        return;
    }
    show_or_remove(g);
}

ROUTINE(get_water_tile_at_splash) {
    water_tile_below(g, 3u);
}
