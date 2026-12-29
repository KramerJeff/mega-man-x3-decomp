#include "helpers.h"

ROUTINE(update_sliding_wall_block) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sliding_wall_block_start(g); break;
    case 2u: sliding_wall_block_run(g); break;
    case 4u: sliding_wall_block_remove(g); break;
    default: break;
    }
}

ROUTINE(sliding_wall_block_start) {
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj8(g, OBJ_STATE, 2u);
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        set_obj8(g, 0x35u, 0u);
    }
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SLIDING_WALL_BLOCK_START_DATA);
    set_obj16(g, 0x36u, obj16(g, OBJ_X));
    set_obj16(g, 0x38u, obj16(g, OBJ_X));
    set_obj16(g, OBJ_X_SPEED, 0x0080u);
    uint8_t value = 0u;
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj16(g, OBJ_X_SPEED, 0xFF80u);
        value = 0xFFu;
    } else {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
        value = 0u;
    }
    g->a = (value << 8) | 1u;
    set_anim(g);
}

ROUTINE(sliding_wall_block_run) {
    draw_near_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sliding_wall_block_wait_for_player(g); break;
    case 2u: sliding_wall_block_slide(g); break;
    case 4u: sliding_wall_block_stop(g); break;
    default: break;
    }
}

ROUTINE(sliding_wall_block_remove) {
    remove_and_respawn(g);
}

ROUTINE(sliding_wall_block_wait_for_player) {
    if (obj8(g, 0x35u) == 0u && (int16_t)((ram16(g, WRAM_PLAYER_Y) - obj16(g, OBJ_Y)) - 0x0040u) >= 0) {
        return;
    }
    set_obj8(g, 0x34u, 0x3Cu);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(sliding_wall_block_slide) {
    sliding_wall_block_check_shaft_done(g);
    if (g->c) {
        return;
    }
    if (obj8(g, 0x35u) != 4u && obj8(g, 0x3Au) == 0u) {
        add_obj8(g, 0x34u, -1);
        if (obj8(g, 0x34u) == 0u) {
            sliding_wall_block_spawn_next(g);
            add_obj8(g, 0x3Au, 1);
        }
    }
    if ((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x36u)) != 0u) {
        uint16_t value = 0u;
        if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x36u)) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_X) - obj16(g, 0x36u);
        } else {
            value = 0u - (obj16(g, OBJ_X) - obj16(g, 0x36u));
        }
        if (value == 0x0080u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            return;
        }
        uint16_t value_2 = 0u;
        if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, 0x38u)) & 0x8000u) == 0u) {
            value_2 = obj16(g, OBJ_X) - obj16(g, 0x38u);
        } else {
            value_2 = 0u - (obj16(g, OBJ_X) - obj16(g, 0x38u));
        }
        if ((int16_t)(value_2 - 0x0010u) < 0) {
            move_object_x(g);
            if (obj8(g, OBJ_PARAM) == 0u) {
                set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
            }
            start_anim(g, 1u);
            set_obj8(g, OBJ_CONTACT, 0x80u);
            platform_push_player(g);
            sliding_wall_block_crush_player(g);
            touch_player(g);
            if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
                carry_player(g);
            }
            return;
        }
    }
    set_obj16(g, 0x38u, obj16(g, OBJ_X));
    sliding_wall_block_draw_blocks(g);
    move_object_x(g);
    if (obj8(g, OBJ_PARAM) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x40u);
    }
    start_anim(g, 1u);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    platform_push_player(g);
    sliding_wall_block_crush_player(g);
    touch_player(g);
    if ((obj8(g, OBJ_CONTACT) & 1u) != 0u) {
        carry_player(g);
    }
}

ROUTINE(sliding_wall_block_stop) {
    if (obj8(g, 0x35u) == 0u) {
        set_ram8(g, WRAM_SCENE_VARS, ram8(g, WRAM_SCENE_VARS) | 1u);
    }
    set_obj8(g, OBJ_STATE, 4u);
    sliding_wall_block_draw_blocks(g);
}

ROUTINE(sliding_wall_block_crush_player) {
    if (((int8_t)(ram8(g, WRAM_PLAYER_SUB_STATE) - 0x24u) >= 0 && (int8_t)(ram8(g, WRAM_PLAYER_SUB_STATE) - 0x2Cu) < 0 && (ram8(g, WRAM_PLAYER_CONTACT) & 3u) != 0u) || (ram8(g, WRAM_PLAYER_SOLID_SIDES) & 3u) == 3u) {
        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
        damage_player_quietly(g);
    }
}

ROUTINE(sliding_wall_block_draw_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0038u);
    uint8_t value = 0u;
    if (obj8(g, OBJ_STATE) == 4u) {
        if (obj8(g, OBJ_PARAM) != 0u) {
            value = 6u;
        } else {
            value = 5u;
        }
    } else {
        value = 4u;
    }
    set_a8(g, value);
    change_blocks_at(g);
}

ROUTINE(sliding_wall_block_spawn_next) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x38u);
        set_near8(g, g->x + 0x35u, obj8(g, 0x35u) + 1u);
        set_near8(g, g->x + OBJ_SUB_STATE, 2u);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, OBJ_PARAM) ^ 1u);
        uint16_t value = 0u;
        if (near8(g, g->x + OBJ_PARAM) != 0u) {
            value = obj16(g, 0x36u) + 0x0090u;
        } else {
            value = obj16(g, 0x36u) - 0x0090u;
        }
        set_near16(g, g->x + OBJ_X, value);
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 0x0080u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(sliding_wall_block_check_shaft_done) {
    if ((ram8(g, WRAM_SCENE_VARS) & 1u) == 0u || (int16_t)(ram16(g, WRAM_PLAYER_Y) - 0x06AFu) < 0) {
        g->c = false;
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->c = true;
}
