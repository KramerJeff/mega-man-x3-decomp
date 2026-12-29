#include "helpers.h"

ROUTINE(update_ground_thunder) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: ground_thunder_start(g); break;
    case 2u: ground_thunder_run(g); break;
    case 4u:
    case 6u:
    case 8u: ground_thunder_end(g); break;
    case 0x0Au: ground_thunder_remove(g); break;
    default: break;
    }
}

ROUTINE(ground_thunder_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_X_SUB, 0u);
    set_obj8(g, OBJ_Y_SUB, 0u);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x30u) | 6u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Bu);
    start_anim(g, 0x0Au);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)GROUND_THUNDER_START_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)TRIAD_THUNDER_START_DATA);
    uint16_t value = 0u;
    if (obj8(g, OBJ_PARAM) != 0u) {
        value = rom16(g, GROUND_THUNDER_START_DATA_2);
    } else {
        value = 0u - rom16(g, GROUND_THUNDER_START_DATA_2);
    }
    set_obj16(g, OBJ_X_SPEED, value);
    set_obj16(g, 0x37u, value);
    set_obj16(g, OBJ_Y_SPEED, 0u - rom16(g, GROUND_THUNDER_START_DATA_2));
}

ROUTINE(ground_thunder_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: ground_thunder_wait_for_punch(g); break;
    case 2u: ground_thunder_move_along_floor(g); break;
    case 4u: ground_thunder_move_along_wall(g); break;
    default: break;
    }
}

ROUTINE(ground_thunder_check_punch_unused) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x72u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(ground_thunder_wait_for_punch) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y) + 0x0010u);
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x72u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    uint8_t index = 0u;
    if ((ram8(g, WRAM_PLAYER_FRAME_FLAGS) & 0x40u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        collide_terrain(g);
        uint16_t second = g->y;
        draw_on_screen(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(ground_thunder_move_along_floor) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        index = (uint8_t)g->y;
    } else {
        move_object_x(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
                if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
                    set_obj16(g, OBJ_Y_SPEED, 0u - rom16(g, GROUND_THUNDER_START_DATA_2));
                } else {
                    set_obj16(g, OBJ_Y_SPEED, rom16(g, GROUND_THUNDER_START_DATA_2));
                }
                set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
                if ((obj8(g, OBJ_TERRAIN_TOUCH) & 2u) == 0u) {
                    add_obj16(g, OBJ_X, -1);
                } else {
                    add_obj16(g, OBJ_X, 1);
                }
            } else {
                if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) != 0u) {
                    step_anim(g);
                    draw_on_screen(g);
                    return;
                }
                set_ram16(g, 0u, rom8(g, GROUND_THUNDER_MOVE_ALONG_FLOOR_DATA));
                uint16_t value = 0u;
                if ((obj16(g, OBJ_X_SPEED) & 0x8000u) == 0u) {
                    value = ((obj16(g, OBJ_X) & 0xFFF0u) + ram16(g, 0u)) + 1u;
                } else {
                    value = (((obj16(g, OBJ_X) + 0x0010u) & 0xFFF0u) - ram16(g, 0u)) - 1u;
                }
                set_obj16(g, OBJ_X, value);
            }
            set_obj8(g, OBJ_SUB_STATE, 4u);
            step_anim(g);
            draw_on_screen(g);
            return;
        }
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = index;
}

ROUTINE(ground_thunder_move_along_wall) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        move_object_y(g);
        collide_terrain(g);
        if ((obj8(g, OBJ_TERRAIN_TOUCH) & 8u) == 0u) {
            uint8_t index_2 = 0u;
            uint8_t index_3 = 0u;
            if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
                set_obj8(g, OBJ_PROBE_X, 0u - (obj8(g, OBJ_X_SPEED + 1u) << 1));
                set_obj8(g, OBJ_PROBE_Y, rom8(g, GROUND_THUNDER_MOVE_ALONG_WALL_DATA));
                probe_terrain_long(g);
                if ((uint8_t)g->a >= 0x33u) {
                    index_3 = (uint8_t)g->y;
                } else {
                    set_obj8(g, OBJ_PROBE_Y, 0u - obj8(g, OBJ_PROBE_Y));
                    probe_terrain_long(g);
                    if ((uint8_t)g->a >= 0x33u) {
                        index_3 = (uint8_t)g->y;
                    } else {
                        if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
                            index = (uint8_t)g->y;
                            set_obj8(g, OBJ_STATE, 0x0Au);
                            set_obj8(g, OBJ_SUB_STATE, 0u);
                            g->y = index;
                            return;
                        }
                        set_ram16(g, 0u, rom8(g, GROUND_THUNDER_MOVE_ALONG_WALL_DATA));
                        uint16_t value = 0u;
                        if ((obj16(g, OBJ_Y_SPEED) & 0x8000u) != 0u) {
                            value = ((obj16(g, OBJ_Y) - 0x0010u) & 0xFFF0u) + ram16(g, 0u);
                        } else {
                            value = ((obj16(g, OBJ_Y) + 0x0010u) & 0xFFF0u) - ram16(g, 0u);
                        }
                        set_obj16(g, OBJ_Y, value);
                        set_obj16(g, OBJ_X_SPEED, obj16(g, 0x37u));
                        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
                        index_2 = (uint8_t)g->y;
                        set_obj8(g, OBJ_SUB_STATE, 2u);
                        index_3 = index_2;
                    }
                }
                g->y = index_3;
                step_anim(g);
                draw_on_screen(g);
                return;
            }
            index_2 = (uint8_t)g->y;
            set_obj8(g, OBJ_SUB_STATE, 2u);
            index_3 = index_2;
            g->y = index_3;
            step_anim(g);
            draw_on_screen(g);
            return;
        }
        index = (uint8_t)g->y;
    } else {
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    g->y = index;
}

ROUTINE(ground_thunder_end) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(charged_triad_thunder_remove) {
    play_sound_centred(g, 0x4Au);
    ground_thunder_remove(g);
}

ROUTINE(ground_thunder_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}
