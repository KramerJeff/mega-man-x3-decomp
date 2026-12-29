#include "helpers.h"

#define CURSOR_OBJECT 0x0D18u
#define CURSOR_ROW 0x1E5Fu
#define CURSOR_COLUMN 0x1E5Cu
#define PASSWORD_STATE 0x1E98u

ROUTINE(write_ram_list_long) {
    write_ram_list(g);
}

static void write_data_bank(Game *g, uint16_t address, uint8_t value) {
    if (address < 0x2000u) {
        set_ram8(g, address, value);
    } else {
        reg_write8(g, ((uint32_t)g->db << 16) | address, value);
    }
}

ROUTINE(write_ram_list) {
    uint32_t list = (uint32_t)g->db << 16 | rom16(g, WRITE_RAM_LIST_DATA + (uint8_t)g->y);
    uint8_t at = 0u;
    uint8_t runs;
    uint8_t length;
    uint8_t left;
    uint8_t value;
    uint16_t target;
    while ((runs = mem8(g, list + at)) != 0u) {
        at++;
        length = mem8(g, list + at++);
        do {
            target = mem8(g, list + at++);
            target = (uint16_t)(target | (mem8(g, list + at++) << 8));
            left = length;
            for (;;) {
                value = mem8(g, list + at++);
                write_data_bank(g, target, value);
                if (--left == 0u) {
                    break;
                }
                target++;
            }
        } while (--runs != 0u);
    }
}

static void cursor_anim(Game *g, uint8_t anim) {
    set_obj8(g, OBJ_PARAM, anim);
    start_anim(g, anim);
}

static void move_cursor_row(Game *g) {
    uint8_t row = ram8(g, CURSOR_ROW);
    if (row == obj8(g, OBJ_Y_SUB)) {
        return;
    }
    set_obj8(g, OBJ_Y_SUB, row);
    if (row < 4u) {
        if (obj8(g, OBJ_PARAM) != 0x0Eu) {
            cursor_anim(g, 0x0Eu);
        }
        set_obj8(g, OBJ_Y, (uint8_t)(obj8(g, OBJ_Y_SUB) * 40u + 0x23u));
    } else {
        cursor_anim(g, 0x0Du);
        set_obj8(g, OBJ_Y, 0xC2u);
    }
}

ROUTINE(update_password_cursor) {
    uint16_t caller = g->dp;
    g->dp = CURSOR_OBJECT;
    if (obj8(g, OBJ_STATE) == 0u) {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_SPRITE_SET, 0x55u);
        set_obj8(g, OBJ_ATTR, 0x34u);
        set_obj8(g, OBJ_X_SUB, 0xFFu);
        set_obj8(g, OBJ_Y_SUB, 0xFFu);
        set_obj8(g, OBJ_X + 1u, 0u);
        set_obj8(g, OBJ_Y + 1u, 0u);
        cursor_anim(g, 0x0Eu);
        set_obj8(g, OBJ_ATTR, 0x2Eu);
    }
    move_cursor_row(g);
    if (obj8(g, OBJ_Y_SUB) < 4u) {
        uint8_t column = ram8(g, CURSOR_COLUMN);
        set_obj8(g, OBJ_X_SUB, column);
        set_obj8(g, OBJ_X, (uint8_t)(column * 48u + 0x38u));
    } else {
        set_obj8(g, OBJ_X, 0x30u);
    }
    step_anim(g);
    if (ram8(g, PASSWORD_STATE) == 8u) {
        set_ram8(g, CURSOR_ROW, 4u);
        draw_on_screen(g);
    } else if (ram8(g, WRAM_BACK_LAYER_STATE) == 0u) {
        draw_on_screen(g);
    }
    g->dp = caller;
}
