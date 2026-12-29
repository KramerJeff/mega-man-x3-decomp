#include "effects/common.h"

#define SPARK_COUNT 0x1Eu

static void start(Game *g) {
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_ATTR, (uint8_t)((ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 4u));
    set_obj8(g, OBJ_SPRITE_SET, 0x17u);
    set_obj8(g, OBJ_LAYER, 0xFFu);
    set_obj8(g, OBJ_Y_ACCEL, 0x78u);
    start_anim(g, obj8(g, OBJ_PARAM) & 0x7Fu);
    if (!(obj8(g, OBJ_PARAM) & 0x80u)) {
        return;
    }
    if (obj8(g, OBJ_SPAWN_FLAG) != 0u) {
        set_obj_bits(g, OBJ_ATTR, 0x40u);
        set_obj16(g, OBJ_X_SPEED, 0xFF40u);
    } else {
        clear_obj_bits(g, OBJ_ATTR, 0x40u);
        set_obj16(g, OBJ_X_SPEED, 0x00C0u);
    }
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
}

static void fly(Game *g) {
    move_object(g);
    uint16_t speed = obj16(g, OBJ_X_SPEED);
    bool leftward = (speed & 0x8000u) != 0u;
    speed = (uint16_t)(leftward ? speed + 6u : speed - 6u);
    if (((speed & 0x8000u) != 0u) != leftward) {
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X_SPEED, speed);
    draw_on_screen(g);
}

ROUTINE(hit_spark_count_down) {
    add_obj8(g, SPARK_COUNT, -1);
    if (obj8(g, SPARK_COUNT) == 0u) {
        remove_object(g);
    } else {
        draw_on_screen(g);
    }
}

ROUTINE(update_hit_spark) {
    if (obj8(g, OBJ_STATE) == 0u) {
        start(g);
    }
    step_anim(g);
    if (obj8(g, OBJ_PARAM) & 0x80u) {
        fly(g);
    } else if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        remove_object(g);
    } else {
        draw_on_screen(g);
    }
}
