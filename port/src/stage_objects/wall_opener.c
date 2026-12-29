#include "stage_objects/common.h"

#define BLOCK_LIST OBJ_SPAWN_FLAG
#define OPEN_DELAY OBJ_STEP

ROUTINE(wall_opener_wait_clear) {
    g->x = obj8(g, OBJ_PARAM);
    if (ram8(g, WRAM_CHECKPOINT) >= table8(g, WALL_OPENER_WAIT_CLEAR_DATA_2, g->x)) {
        set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, (uint16_t)((obj16(g, OBJ_X) + 0x10u) & 0xFFF0u));
        remove_and_respawn(g);
        return;
    }
    for (uint16_t slot = 0x0D18u; slot < 0x10D8u; slot = (uint16_t)(slot + 0x40u)) {
        if (ram16(g, slot + OBJ_ACTIVE) != 0u) {
            g->x = slot;
            return;
        }
    }
    set_obj16(g, BLOCK_LIST, (uint16_t)(obj8(g, OBJ_PARAM) * 6u + 0xDF31u));
    g->x = 0xD8u;
    g->y &= 0xFFu;
    set_obj8(g, OPEN_DELAY, 0x3Cu);
    set_obj8(g, OBJ_STATE, 2u);
}

static bool delay_over(Game *g) {
    add_obj8(g, OPEN_DELAY, -1);
    return obj8(g, OPEN_DELAY) == 0u;
}

static void load_block(Game *g) {
    set_ram16(g, 0x0008u, mem16(g, 0x060000u | obj16(g, BLOCK_LIST)));
    set_ram16(g, 0x0000u, obj16(g, OBJ_X));
    set_ram16(g, 0x0002u, obj16(g, OBJ_Y));
}

static void write_block(Game *g) {
    set_block_long(g);
    redraw_front_block_long(g);
}

static void open_and_continue(Game *g, uint8_t state) {
    if (!delay_over(g)) {
        return;
    }
    spawn_explosion(g);
    load_block(g);
    set_obj16(g, OBJ_Y, (uint16_t)(obj16(g, OBJ_Y) + 0x10u));
    set_obj16(g, BLOCK_LIST, (uint16_t)(obj16(g, BLOCK_LIST) + 2u));
    write_block(g);
    set_obj8(g, OPEN_DELAY, 0x0Au);
    set_obj8(g, OBJ_STATE, state);
}

ROUTINE(wall_opener_top) {
    open_and_continue(g, 4u);
}

ROUTINE(wall_opener_middle) {
    open_and_continue(g, 6u);
}

ROUTINE(wall_opener_bottom) {
    if (!delay_over(g)) {
        return;
    }
    spawn_explosion(g);
    g->x = (uint16_t)(obj8(g, OBJ_PARAM) * 2u);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, table16(g, WALL_OPENER_BOTTOM_CAMERA_TARGET_MAX_X, g->x));
    load_block(g);
    narrow_index(g);
    write_block(g);
    g->x = obj8(g, OBJ_PARAM);
    uint8_t checkpoint = table8(g, WALL_OPENER_WAIT_CLEAR_DATA_2, g->x);
    if (!(checkpoint & 0x80u)) {
        set_ram8(g, WRAM_CHECKPOINT, checkpoint);
    }
    remove_object(g);
}

ROUTINE(update_wall_opener) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: wall_opener_wait_clear(g); break;
    case 2u: wall_opener_top(g); break;
    case 4u: wall_opener_middle(g); break;
    case 6u: wall_opener_bottom(g); break;
    default: break;
    }
}
