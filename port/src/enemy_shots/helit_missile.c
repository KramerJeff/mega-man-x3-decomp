#include "helpers.h"

ROUTINE(update_helit_missile) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: helit_missile_start(g); break;
    case 2u: helit_missile_run(g); break;
    case 4u: helit_missile_remove(g); break;
    case 6u: helit_missile_caught(g); break;
    case 8u: helit_missile_resume(g); break;
    case 0x0Au: helit_missile_stunned(g); break;
    default: break;
    }
}

ROUTINE(helit_missile_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_WEAKNESS, 3u);
    set_obj8(g, OBJ_HEALTH, 6u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, 0x38u, 0x78u);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    start_anim(g, 2u);
    set_obj16(g, OBJ_Y_SPEED, 0xFF00u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)HELIT_MISSILE_START_DATA);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(helit_missile_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            helit_missile_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(helit_missile_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    helit_missile_run(g);
}

ROUTINE(helit_missile_stunned) {
    run_enemy_stun(g);
}

ROUTINE(helit_missile_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: helit_missile_drop_and_aim(g); break;
    case 2u: helit_missile_fly(g); break;
    default: break;
    }
    step_anim(g);
    uint16_t second_2 = g->y;
    check_far_off_screen(g);
    uint8_t index = 0u;
    uint8_t index_3 = 0u;
    if (!g->c) {
        take_shot_hits(g);
        uint8_t index_2 = 0u;
        if (!g->z) {
            if (g->n) {
                index_2 = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                index_3 = index_2;
                g->y = index_3;
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        }
        hurt_player_on_touch(g);
        uint16_t second = g->y;
        if (!g->z) {
            index_2 = (uint8_t)g->y;
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            index_3 = index_2;
        } else {
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) != 0u) {
                index_3 = second;
            } else {
                index = second;
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 4u);
                index_3 = index;
            }
        }
        g->y = index_3;
        return;
    }
    index = second_2;
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    index_3 = index;
    g->y = index_3;
}

ROUTINE(helit_missile_drop_and_aim) {
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        move_object(g);
        helit_missile_check_terrain(g);
        if (obj8(g, 0x35u) != 0u) {
            if ((uint16_t)(obj16(g, OBJ_Y) + 0x0018u) < ram16(g, WRAM_PLAYER_Y)) {
                index_3 = (uint8_t)g->y;
            } else {
                set_obj16(g, OBJ_X_SPEED, 0xFDC0u);
                index_2 = (uint8_t)g->y;
                set_obj16(g, OBJ_Y_SPEED, 0u);
                set_obj8(g, OBJ_SUB_STATE, 2u);
                if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                    index_3 = index_2;
                } else {
                    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
                    index_3 = index_2;
                }
            }
        } else if (obj16(g, OBJ_Y) < ram16(g, WRAM_PLAYER_Y)) {
            index_3 = (uint8_t)g->y;
        } else {
            index = (uint8_t)g->y;
            set_obj16(g, OBJ_X_SPEED, 0xFDA0u);
            index_2 = index;
            set_obj16(g, OBJ_Y_SPEED, 0u);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                index_3 = index_2;
            } else {
                set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
                index_3 = index_2;
            }
        }
        g->y = index_3;
        return;
    }
    index = (uint8_t)g->y;
    set_obj16(g, OBJ_X_SPEED, 0xFDA0u);
    index_2 = index;
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index_3 = index_2;
    } else {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        index_3 = index_2;
    }
    g->y = index_3;
}

ROUTINE(helit_missile_fly) {
    add_obj8(g, 0x38u, -1);
    uint8_t index = 0u;
    if (obj8(g, 0x38u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index = (uint8_t)g->y;
    } else {
        move_object(g);
        helit_missile_check_terrain(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(helit_missile_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        remove_enemy(g);
    } else {
        spawn_explosion(g);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(helit_missile_check_terrain) {
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 0x0Cu) != 0u || (obj8(g, OBJ_TERRAIN_TOUCH) & 3u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
    }
}
