#include "weapons/chain.h"

ROUTINE(update_charged_gravity_well) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_gravity_well_start(g); break;
    case 0x02u: charged_gravity_well_run(g); break;
    case 0x04u:
    case 0x08u: charged_gravity_well_run(g); break;
    case 0x06u: charged_gravity_well_run(g); break;
    case 0x0Au: charged_gravity_well_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_gravity_well_start) {
    set_obj8(g, OBJ_STATE, 2u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    set_obj8(g, OBJ_TILE_SET, 0x1Du);
    set_obj8(g, OBJ_TILE_SET + 1u, 0xE3u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Fu);
    start_anim(g, 4u);
    load_frame_tiles(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0xC0u);
    set_obj16(g, 0x37u, 0x012Cu);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0u);
}

ROUTINE(charged_gravity_well_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: charged_gravity_well_wait_for_arm(g); break;
    case 2u: charged_gravity_well_rise(g); break;
    case 4u: charged_gravity_well_lift(g); break;
    default: break;
    }
}

ROUTINE(charged_gravity_well_check_pose_unused) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) == 0x6Eu) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
    }
}

ROUTINE(charged_gravity_well_wait_for_arm) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x6Eu) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    if ((ram8(g, WRAM_PLAYER_FRAME_FLAGS) & 0x40u) != 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        place_shot_above_player(g);
        set_obj8(g, OBJ_VISIBLE, 1u);
    }
}

ROUTINE(charged_gravity_well_rise) {
    move_brake_both_signed(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_INVULNERABLE, 0u);
        return;
    }
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(charged_gravity_well_lift) {
    add_obj16(g, 0x37u, -1);
    if (obj16(g, 0x37u) == 0u) {
        check_lifted_objects_left(g);
        if (!g->c) {
            set_ram8(g, WRAM_PLAYER_FLAGS, ram8(g, WRAM_PLAYER_FLAGS) & 0xF7u);
            set_obj8(g, OBJ_STATE, 0x0Au);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        add_obj16(g, 0x37u, 1);
    }
    set_ram8(g, 2u, 1u);
    gravity_well_catch_enemies(g);
    gravity_well_catch_enemy_shots(g);
    gravity_well_catch_effects(g);
    add_obj8(g, 0x39u, 1);
    if ((obj8(g, 0x39u) & 3u) == 0u) {
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            set_near8(g, slot, 0x88u);
            set_near8(g, slot + OBJ_TYPE, 0x10u);
            set_near8(g, slot + OBJ_ATTR, obj8(g, OBJ_ATTR));
            set_near8(g, slot + OBJ_TILE_BASE, 0u);
            random(g);
            set_near8(g, slot + OBJ_PARAM, ((uint8_t)g->a & 3u) + 3u);
            set_near8(g, slot + OBJ_SUB_STATE, 0x1Cu);
            random(g);
            set_ram16(g, 0u, ((uint8_t)g->a & 0x7Fu) + ram16(g, WRAM_CAMERA_X));
            uint16_t value = 0u;
            if ((obj8(g, 0x39u) & 4u) == 0u) {
                value = obj8(g, 0x39u) & 4u;
            } else {
                value = 0x0080u;
            }
            set_near16(g, slot + OBJ_X, value + ram16(g, 0u));
            set_near16(g, slot + OBJ_Y, ram16(g, WRAM_CAMERA_Y) + 0x00E0u);
            set_near16(g, slot + OBJ_X_SPEED, 0u);
            set_near16(g, slot + OBJ_Y_SPEED, 0x1000u);
            set_near16(g, slot + OBJ_Y_ACCEL, 0u);
        }
    }
}

ROUTINE(check_lifted_objects_left) {
    set_ram16(g, 0x10u, 0x0040u);
    set_ram16(g, 0x14u, 0x10D8u);
    g->y = 0x0D18u;
    check_lifted_objects_in_list(g);
    if (g->z) {
        set_ram16(g, 0x10u, 0x0040u);
        set_ram16(g, 0x14u, 0x1518u);
        g->y = 0x1318u;
        check_lifted_objects_in_list(g);
        if (g->z) {
            g->c = false;
            return;
        }
    }
    g->c = true;
}

ROUTINE(check_lifted_objects_in_list) {
    set_ram16(g, 0u, 0u);
    uint16_t index = g->y;
    for (;;) {
        if (near8(g, index) != 0u && near8(g, index + OBJ_STATE) == 6u && near8(g, index + OBJ_VISIBLE) == 0u && (near8(g, index + 0x33u) & 0x40u) != 0u) {
            add_ram8(g, 0u, 1);
            break;
        }
        if ((uint16_t)(index + ram16(g, 0x10u)) >= ram16(g, 0x14u)) {
            break;
        }
        index = index + ram16(g, 0x10u);
    }
    g->y = index;
    g->z = ram16(g, 0u) == 0u;
}

ROUTINE(charged_gravity_well_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}
