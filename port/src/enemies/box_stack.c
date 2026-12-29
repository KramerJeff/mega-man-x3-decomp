#include "helpers.h"

ROUTINE(update_box_stack) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: box_stack_start(g); break;
    case 2u: box_stack_run(g); break;
    case 4u: box_stack_remove(g); break;
    case 6u:
    case 0x0Au: box_stack_resume_when_free(g); break;
    case 8u: box_stack_resume(g); break;
    default: break;
    }
}

ROUTINE(box_stack_start) {
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        set_ram8(g, 0x1CD90u, 0u);
        remove_object(g);
        return;
    }
    set_a8(g, 0x13u);
    init_object_as(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Fu);
    set_obj8(g, OBJ_HEALTH, 8u);
    set_obj8(g, OBJ_DAMAGE, 8u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    if (((ram8(g, 0x1CD90u) & obj8(g, OBJ_PARAM)) & 0x7Fu) != 0u) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0018u);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)BOX_STACK_START_HITBOX);
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, 0x35u, 0x1Eu);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_STEP, 0u);
        g->a = (high_byte((uint16_t)BOX_STACK_START_HITBOX) << 8) | 2u;
        set_anim(g);
        return;
    }
    set_obj16(g, OBJ_HITBOX, (uint16_t)BOX_STACK_START_DATA);
    set_obj16(g, 0x3Au, 0u);
    set_obj8(g, 0x37u, 4u);
    if ((obj8(g, OBJ_PARAM) & 1u) != 0u) {
        set_obj8(g, 0x37u, 5u);
    }
    box_stack_spawn_boxes(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 6u);
    set_obj8(g, OBJ_STEP, 1u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, 0x3Bu, 0u);
    start_anim(g, 2u);
}

ROUTINE(box_stack_resume_when_free) {
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, 0x35u, 0u);
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) != 0u) {
                step_anim(g);
                return;
            }
            if (obj8(g, OBJ_STEP) == 0u) {
                set_obj8(g, OBJ_STATE, 4u);
            }
            return;
        }
    }
    box_stack_run(g);
}

ROUTINE(box_stack_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    box_stack_run(g);
}

ROUTINE(box_stack_run) {
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    touch_player(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: box_stack_drop_wait(g); break;
    case 2u: box_stack_drop(g); break;
    case 4u: box_stack_break(g); break;
    case 6u: box_stack_stand(g); break;
    case 8u: box_stack_do_nothing(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if ((int8_t)(obj8(g, OBJ_STEP) - 2u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        if (g->n) {
            set_obj8(g, 0x35u, 0u);
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            index = (uint8_t)g->y;
        } else if (obj8(g, OBJ_STEP) != 0u) {
            index = (uint8_t)g->y;
        } else {
            hurt_player_on_touch(g);
            index = (uint8_t)g->y;
        }
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = index;
        step_anim(g);
        return;
    }
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->y = index;
}

ROUTINE(box_stack_drop_wait) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(box_stack_drop) {
    uint16_t second = g->y;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_Y) + 0x00F0u) - obj16(g, OBJ_Y)) & 0x8000u) != 0u) {
        if (obj8(g, OBJ_STEP) == 0u) {
            set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x001Cu);
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, 0x35u, 0x3Cu);
            set_obj8(g, OBJ_HEALTH, 8u);
            set_obj8(g, OBJ_DAMAGE, 8u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        if ((uint8_t)(obj8(g, OBJ_STEP) - 1u) != 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, 0x3Au, 0xFFu);
        set_obj8(g, OBJ_STEP, 0u);
        set_ram8(g, 0x1CD90u, (obj8(g, OBJ_PARAM) & 0x7Fu) | ram8(g, 0x1CD90u));
        set_obj16(g, OBJ_HITBOX, (uint16_t)BOX_STACK_START_HITBOX);
        set_obj8(g, OBJ_STATE, 0u);
        return;
    }
    move_brake_both(g);
    uint8_t index = 0u;
    if (((uint16_t)(ram16(g, WRAM_CAMERA_Y) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        index = second;
    } else {
        collide_terrain(g);
        if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, 0x35u, 0x1Cu);
            set_obj8(g, 0x36u, 0u);
            play_sound_centred(g, 0x31u);
            set_a8(g, 0x20u);
            g->x = 2u;
            g->y = 1u;
            start_shake_y_with(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(box_stack_break) {
    if ((int8_t)(obj8(g, 0x36u) - 6u) < 0) {
        set_ram16(g, 0u, 0xFFE9u);
        set_ram16(g, 2u, 0xFFE9u);
        set_ram16(g, 4u, 0x001Fu);
        set_ram16(g, 6u, 0x001Fu);
        set_ram8(g, 8u, 0u);
        add_obj8(g, 0x36u, 1);
        spawn_random_explosions(g);
        return;
    }
    if (obj8(g, OBJ_STEP) == 0u) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x001Cu);
        set_obj16(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, 0x35u, 0x3Cu);
        set_obj8(g, OBJ_HEALTH, 8u);
        set_obj8(g, OBJ_DAMAGE, 8u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if ((uint8_t)(obj8(g, OBJ_STEP) - 1u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    set_obj8(g, 0x3Au, 0xFFu);
    set_obj8(g, OBJ_STEP, 0u);
    set_ram8(g, 0x1CD90u, (obj8(g, OBJ_PARAM) & 0x7Fu) | ram8(g, 0x1CD90u));
    set_obj16(g, OBJ_HITBOX, (uint16_t)BOX_STACK_START_HITBOX);
    set_obj8(g, OBJ_STATE, 0u);
}

ROUTINE(box_stack_stand) {
    uint8_t index = 0u;
    if ((uint8_t)(obj8(g, OBJ_STEP) - 1u) == 0u) {
        index = (uint8_t)g->y;
    } else if ((uint8_t)(obj8(g, OBJ_STEP) - 2u) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_LAYER, 6u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    } else {
        if (near8(g, obj16(g, 0x38u) + 0x3Au) != 0u) {
            set_obj8(g, 0x35u, 0u);
            set_obj8(g, 0x36u, 0u);
            set_obj8(g, OBJ_SUB_STATE, 4u);
            g->y = (uint8_t)g->y;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(box_stack_do_nothing) {
    (void)g;
}

ROUTINE(box_stack_remove) {
    if (obj8(g, OBJ_STEP) != 0u) {
        remove_object(g);
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(box_stack_spawn_boxes) {
    uint16_t value = 0u;
    do {
        find_enemy_slot(g);
        if (!g->z) {
            value = g->a;
        } else {
            set_near8(g, g->x, near8(g, g->x) + 1u);
            set_near8(g, g->x + OBJ_TYPE, 0x4Bu);
            set_near8(g, g->x + 0x37u, obj8(g, 0x37u));
            set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
            set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
            set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_near8(g, g->x + OBJ_WEAKNESS, obj8(g, OBJ_WEAKNESS));
            set_near8(g, g->x + OBJ_HEALTH, 8u);
            set_near8(g, g->x + OBJ_DAMAGE, 8u);
            set_near8(g, g->x + OBJ_STATE, 2u);
            set_near8(g, g->x + OBJ_SUB_STATE, 6u);
            set_near8(g, g->x + OBJ_STEP, 2u);
            set_obj16(g, 0x3Au, obj16(g, 0x3Au) - 0x0030u);
            set_near16(g, g->x + OBJ_Y, obj16(g, 0x3Au) + obj16(g, OBJ_Y));
            set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
            set_near16(g, g->x + OBJ_HITBOX, (uint16_t)BOX_STACK_START_HITBOX);
            set_near16(g, g->x + 0x38u, g->dp);
            value = g->dp;
        }
        add_obj8(g, 0x37u, -1);
    } while (obj8(g, 0x37u) != 0u);
    g->a = value;
}
