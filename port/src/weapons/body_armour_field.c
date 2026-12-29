#include "helpers.h"

ROUTINE(update_body_armour_field) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_TILE_BASE, 0x38u);
        set_obj8(g, OBJ_LAYER, 0u);
        set_obj8(g, OBJ_Y_SPEED, 3u);
        set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 4u);
        set_obj16(g, OBJ_X_SPEED, 0x012Cu);
        set_obj8(g, OBJ_SPRITE_SET, 0x65u);
        g->a = 0x0100u;
        set_anim(g);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_FRAME_FLAGS));
        g->y = 0x0026u;
        queue_uploads_long(g);
        index = (uint8_t)g->y;
    }
    if (ram8(g, WRAM_PLAYER_CHARACTER) == 0u && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x2Cu && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x76u && (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        g->y = index;
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: body_armour_field_open(g); break;
        case 2u: body_armour_field_hold(g); break;
        case 4u: body_armour_field_fade_out(g); break;
        default: break;
        }
        return;
    }
    set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) & 0x0Fu);
    g->y = index;
    remove_object(g);
}

ROUTINE(body_armour_field_open) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_PLAYER_FLAGS) & 0x30u) != 0u) {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    g->y = index;
    body_armour_field_follow(g);
    draw_on_screen(g);
}

ROUTINE(body_armour_field_hold) {
    add_obj16(g, OBJ_X_SPEED, -1);
    if (obj16(g, OBJ_X_SPEED) == 0u || (ram8(g, WRAM_PLAYER_FLAGS) & 0x80u) == 0u) {
        set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) & 0x0Fu);
        remove_object(g);
        return;
    }
    body_armour_field_follow(g);
    add_obj8(g, OBJ_Y_SPEED, -1);
    if (obj8(g, OBJ_Y_SPEED) != 0u) {
        return;
    }
    set_obj8(g, OBJ_Y_SPEED, 3u);
    draw_on_screen(g);
}

ROUTINE(body_armour_field_fade_out) {
    add_obj16(g, OBJ_X_SPEED, -1);
    if (obj16(g, OBJ_X_SPEED) == 0u) {
        set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) & 0x0Fu);
        remove_object(g);
        return;
    }
    body_armour_field_follow(g);
    add_obj8(g, OBJ_Y_SPEED, -1);
    if (obj8(g, OBJ_Y_SPEED) != 0u) {
        return;
    }
    set_obj8(g, OBJ_Y_SPEED, 3u);
    draw_on_screen(g);
}

ROUTINE(body_armour_field_follow) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    uint16_t player_y = ram16(g, WRAM_PLAYER_Y);
    set_obj16(g, OBJ_Y, player_y);
    set_a8(g, player_y);
    step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        uint8_t group = obj8(g, OBJ_GROUP);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_FRAME_FLAGS));
        if (obj8(g, OBJ_FRAME_FLAGS) == group) {
            index = (uint8_t)g->y;
        } else {
            g->y = (uint8_t)(((obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) + 0x13u) << 1);
            queue_uploads_long(g);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}
