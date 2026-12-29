#include "helpers.h"

ROUTINE(update_splash_ray) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: splash_ray_start(g); break;
    case 2u: splash_ray_fly(g); break;
    case 4u:
    case 6u:
    case 8u: splash_ray_hit(g); break;
    case 0x0Au: splash_ray_remove(g); break;
    default: break;
    }
}

ROUTINE(splash_ray_start) {
    add_obj8(g, OBJ_STATE, 1);
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    uint8_t value_2 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        value_2 = rom8(g, SPLASH_RAY_START_DATA_3 + (obj8(g, OBJ_PARAM) & 0x7Fu));
    } else {
        uint8_t value = 0u;
        if ((obj8(g, OBJ_ATTR) & 0x40u) != 0u) {
            value = rom8(g, SPLASH_RAY_START_DATA_2 + obj8(g, OBJ_PARAM));
        } else {
            value = (rom8(g, SPLASH_RAY_START_DATA_2 + obj8(g, OBJ_PARAM)) + 0x10u) & 0x1Fu;
        }
        value_2 = value;
    }
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)(value_2 << 2)) << 3);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)(value_2 << 2)) << 3);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPLASH_RAY_START_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)RAY_SPLASHER_START_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Du);
    g->a = (high_byte((uint16_t)RAY_SPLASHER_START_DATA) << 8) | 3u;
    set_anim(g);
    claim_shot_buffer(g);
    set_obj8(g, 0x38u, (uint8_t)g->a);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x3Eu, 0u);
    set_obj16(g, 0x39u, ((uint16_t)(((uint8_t)g->y << 8) | 0u) >> 1) + 0xB800u);
    clear_shot_positions(g);
    splash_ray_spawn_trail(g);
    draw_on_screen(g);
}

ROUTINE(splash_ray_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    } else {
        move_object(g);
    }
    record_shot_position(g);
    draw_on_screen(g);
}

ROUTINE(splash_ray_hit) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        start_anim(g, 6u);
        end_shot_positions(g);
        draw_on_screen(g);
        return;
    }
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
    end_shot_positions(g);
    draw_on_screen(g);
}

ROUTINE(splash_ray_remove) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_INVULNERABLE, 1);
        set_obj8(g, 0x37u, 8u);
        return;
    }
    if (obj8(g, OBJ_SUB_STATE) == 2u) {
        remove_enemy(g);
        return;
    }
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) != 0u) {
        end_shot_positions(g);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_ram8(g, WRAM_SHOT_BUFFERS_USED, ram8(g, WRAM_SHOT_BUFFERS_USED) & (obj8(g, 0x38u) ^ 0xFFu));
}
