#include "helpers.h"

ROUTINE(update_extra_life_item) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: extra_life_start(g); break;
    case 2u: extra_life_run(g); break;
    case 4u: extra_life_remove(g); break;
    default: break;
    }
    extra_life_set_pickup_box(g);
}

ROUTINE(extra_life_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_DAMAGE, 0xFFu);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 2u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, obj8(g, OBJ_ATTR));
    draw_on_screen(g);
    set_obj8(g, OBJ_SPRITE_SET, 0x11u);
    start_anim(g, 0u);
}

ROUTINE(extra_life_run) {
    check_far_off_screen(g);
    if (!g->c) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: extra_life_pop_up(g); break;
        case 2u: extra_life_fall(g); break;
        case 4u: extra_life_rest(g); break;
        default: break;
        }
        return;
    }
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    remove_and_respawn(g);
}

ROUTINE(extra_life_pop_up) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj16(g, OBJ_X_SPEED, 0u);
        set_obj16(g, OBJ_Y_SPEED, 0x02F5u);
        if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
            set_obj16(g, OBJ_Y_SPEED, 0u);
        }
        set_obj8(g, OBJ_Y_ACCEL, 0x37u);
        set_obj8(g, OBJ_X_ACCEL, 0u);
        g->y = obj8(g, OBJ_PARAM);
        return;
    }
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
        move_brake_both(g);
        draw_on_screen(g);
        if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) == 0u) {
            item_collide_terrain(g);
            uint16_t second = g->y;
            uint8_t index = 0u;
            if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
                index = (uint8_t)g->y;
            } else if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
                index = (uint8_t)g->y;
            } else {
                g->x = 0x09D8u;
                check_overlap(g);
                if (g->c) {
                    if (9u != ram8(g, WRAM_LIVES)) {
                        if (9u >= ram8(g, WRAM_LIVES)) {
                            play_sound_centred(g, 0x1Au);
                            add_ram8(g, WRAM_LIVES, 1);
                        } else {
                            set_ram8(g, WRAM_LIVES, 9u);
                        }
                    }
                    set_obj8(g, OBJ_STATE, 4u);
                    g->y = (uint8_t)second;
                    return;
                }
                index = second;
            }
            g->y = index;
            step_anim(g);
            return;
        }
    }
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
}

ROUTINE(extra_life_fall) {
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
        set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        if ((obj8(g, OBJ_DAMAGE) & 0x80u) != 0u) {
            set_obj8(g, OBJ_DAMAGE, 0xF0u);
        }
        set_obj8(g, OBJ_HEALTH, 0u);
    }
    move_brake_both(g);
    if ((int16_t)(obj16(g, OBJ_Y_SPEED) - 0xFB00u) < 0) {
        set_obj16(g, OBJ_Y_SPEED, 0xFB00u);
    }
    if (obj8(g, OBJ_DAMAGE) >= 0x3Cu || (ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
        draw_on_screen(g);
    }
    item_collide_terrain(g);
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        index = (uint8_t)g->y;
    } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        index = (uint8_t)g->y;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            if (9u != ram8(g, WRAM_LIVES)) {
                if (9u >= ram8(g, WRAM_LIVES)) {
                    play_sound_centred(g, 0x1Au);
                    add_ram8(g, WRAM_LIVES, 1);
                } else {
                    set_ram8(g, WRAM_LIVES, 9u);
                }
            }
            set_obj8(g, OBJ_STATE, 4u);
            g->y = (uint8_t)second;
            return;
        }
        index = second;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(extra_life_rest) {
    item_collide_terrain(g);
    uint16_t second = g->y;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj8(g, OBJ_Y_SPEED, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 0u);
        return;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_WEAKNESS) == 0u && (obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        if (obj8(g, OBJ_DAMAGE) < 0x3Cu) {
            add_obj8(g, OBJ_HEALTH, -1);
        }
        add_obj8(g, OBJ_DAMAGE, -1);
        if (obj8(g, OBJ_DAMAGE) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        if ((obj8(g, OBJ_HEALTH) & 1u) != 0u) {
            if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
                index = second;
            } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
                index = second;
            } else {
                g->x = 0x09D8u;
                check_overlap(g);
                if (g->c) {
                    if (9u != ram8(g, WRAM_LIVES)) {
                        if (9u >= ram8(g, WRAM_LIVES)) {
                            play_sound_centred(g, 0x1Au);
                            add_ram8(g, WRAM_LIVES, 1);
                        } else {
                            set_ram8(g, WRAM_LIVES, 9u);
                        }
                    }
                    set_obj8(g, OBJ_STATE, 4u);
                    g->y = (uint8_t)second;
                    return;
                }
                index = second;
            }
            g->y = index;
            step_anim(g);
            return;
        }
    }
    draw_on_screen(g);
    if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u) {
        index = second;
    } else if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        index = second;
    } else {
        g->x = 0x09D8u;
        check_overlap(g);
        if (g->c) {
            if (9u != ram8(g, WRAM_LIVES)) {
                if (9u >= ram8(g, WRAM_LIVES)) {
                    play_sound_centred(g, 0x1Au);
                    add_ram8(g, WRAM_LIVES, 1);
                } else {
                    set_ram8(g, WRAM_LIVES, 9u);
                }
            }
            set_obj8(g, OBJ_STATE, 4u);
            g->y = (uint8_t)second;
            return;
        }
        index = second;
    }
    g->y = index;
    step_anim(g);
}

ROUTINE(extra_life_remove) {
    remove_object(g);
}

ROUTINE(extra_life_set_pickup_box) {
    if (obj8(g, OBJ_WEAKNESS) == 0u) {
        set_obj16(g, OBJ_HITBOX, (uint16_t)EXTRA_LIFE_SET_PICKUP_BOX_DATA);
    } else {
        set_obj16(g, OBJ_HITBOX, (uint16_t)ITEM_SET_PICKUP_BOX_DATA_3);
    }
    g->y = (uint8_t)g->y;
}
