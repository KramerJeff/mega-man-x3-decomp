#include "helpers.h"

ROUTINE(update_crawfish_shot) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: crawfish_shot_start(g); break;
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: crawfish_shot_run(g); break;
    case 4u: crawfish_shot_remove(g); break;
    default: break;
    }
}

ROUTINE(crawfish_shot_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
}

ROUTINE(crawfish_shot_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) != 4u) {
        switch (obj8(g, 0x37u)) {
        case 0u: crawfish_claw_run(g); break;
        case 2u: crawfish_crawler_run(g); break;
        case 4u: crawfish_shot_unused_kind(g); break;
        case 6u: crawfish_shove_run(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, 0x37u, 6u);
    crawfish_shot_remove(g);
}

ROUTINE(crawfish_claw_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_claw_launch(g); break;
    case 2u: crawfish_claw_fly(g); break;
    case 4u: crawfish_claw_return(g); break;
    default: break;
    }
    take_shot_hits(g);
    hurt_player_on_touch(g);
    step_anim(g);
    load_frame_tiles(g);
}

ROUTINE(crawfish_claw_launch) {
    set_obj8(g, 0x35u, near8(g, obj16(g, 0x38u) + 0x35u));
    uint8_t index = 0u;
    if (obj8(g, 0x35u) == 0u) {
        if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
            index = 0x60u;
        } else {
            index = 0x20u;
        }
    } else if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        index = 0x70u;
    } else {
        index = 0x10u;
    }
    set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + index) << 1);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + index) << 1);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRAWFISH_CLAW_LAUNCH_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)CRAWFISH_FRAME_TILES);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x40u);
    set_obj8(g, 0x3Au, 0u);
    set_obj8(g, OBJ_STEP, 2u);
    set_obj8(g, OBJ_DAMAGE, 4u);
    set_obj8(g, OBJ_HEALTH, 4u);
    set_obj8(g, OBJ_WEAKNESS, 0x0Du);
    g->a = (high_byte((uint16_t)CRAWFISH_FRAME_TILES) << 8) | (uint8_t)(obj8(g, 0x35u) + 8u);
    set_anim(g);
    draw_on_screen(g);
}

ROUTINE(crawfish_claw_fly) {
    add_obj8(g, 0x3Au, 1);
    move_object(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if (obj8(g, OBJ_TERRAIN_TOUCH) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
        set_obj16(g, OBJ_Y_SPEED, 0u - obj16(g, OBJ_Y_SPEED));
        g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | (uint8_t)(obj8(g, 0x35u) + 7u);
        set_anim(g);
        set_obj8(g, OBJ_STEP, 4u);
        index = (uint8_t)g->y;
    }
    draw_on_screen(g);
    g->y = index;
}

ROUTINE(crawfish_claw_return) {
    add_obj8(g, 0x3Au, -1);
    if (obj8(g, 0x3Au) != 0u) {
        move_object(g);
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_near8(g, obj16(g, 0x38u) + 0x3Cu, near8(g, obj16(g, 0x38u) + 0x3Cu) | 0x80u);
    g->y = (uint8_t)g->y;
}

ROUTINE(crawfish_crawler_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_crawler_begin(g); break;
    case 2u: crawfish_crawler_crawl(g); break;
    case 4u: crawfish_crawler_fly_at_player(g); break;
    case 6u: crawfish_crawler_grab_player(g); break;
    case 8u: crawfish_crawler_drag_player_down(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(crawfish_crawler_begin) {
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRAWFISH_CRAWLER_BEGIN_DATA);
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, 1u);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 0xFCu;
    } else {
        value = 4u;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, 0x3Bu, 8u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, 0x3Cu, 0u);
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, OBJ_STEP, 2u);
    g->a = (high_byte((uint16_t)CRAWFISH_CRAWLER_BEGIN_DATA) << 8) | 0x10u;
    set_anim(g);
}

ROUTINE(crawfish_crawler_crawl) {
    uint16_t second = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x3Bu, 0u);
        g->y = (uint8_t)second;
        return;
    }
    move_object(g);
    if (obj8(g, 0x3Bu) == 0u) {
        direction_to_player(g);
        set_obj16(g, OBJ_X_SPEED, rom16(g, DIRECTION_X_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
        set_obj16(g, OBJ_Y_SPEED, rom16(g, DIRECTION_Y_SPEEDS + (uint8_t)((uint8_t)g->a << 2)) << 1);
        set_obj8(g, OBJ_STEP, 4u);
        return;
    }
    g->y = (uint8_t)second;
    collide_terrain(g);
    if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
        add_obj8(g, 0x3Bu, -1);
        crawfish_crawler_meet_terrain(g);
    }
}

ROUTINE(crawfish_crawler_fly_at_player) {
    uint16_t second = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        set_obj8(g, OBJ_STEP, 6u);
        set_obj8(g, 0x3Bu, 0u);
        g->y = (uint8_t)second;
        return;
    }
    move_object(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = (uint8_t)second;
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    if ((near8(g, obj16(g, 0x38u) + 0x3Cu) & 0x7Fu) != 0u) {
        set_near8(g, obj16(g, 0x38u) + 0x3Cu, near8(g, obj16(g, 0x38u) + 0x3Cu) - 1u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(crawfish_crawler_grab_player) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y) + 0x000Eu);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0100u);
    if (obj8(g, OBJ_Y) < 0xA8u) {
        set_obj8(g, OBJ_Y_ACCEL, 0x40u);
        set_obj8(g, OBJ_STEP, 8u);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    if ((near8(g, obj16(g, 0x38u) + 0x3Cu) & 0x7Fu) != 0u) {
        set_near8(g, obj16(g, 0x38u) + 0x3Cu, near8(g, obj16(g, 0x38u) + 0x3Cu) - 1u);
    }
    g->y = (uint8_t)g->y;
}

ROUTINE(crawfish_crawler_unused_return) {
    (void)g;
}

ROUTINE(crawfish_crawler_drag_player_down) {
    uint16_t second = g->y;
    move_brake_both(g);
    if (obj8(g, OBJ_Y) < 0xA8u) {
        set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
        set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y) - 0x000Eu);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    if ((near8(g, obj16(g, 0x38u) + 0x3Cu) & 0x7Fu) != 0u) {
        set_near8(g, obj16(g, 0x38u) + 0x3Cu, near8(g, obj16(g, 0x38u) + 0x3Cu) - 1u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(crawfish_shot_unused_kind) {
    remove_enemy(g);
}

ROUTINE(crawfish_shove_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: crawfish_shove_begin(g); break;
    case 2u: crawfish_shove_push_player(g); break;
    default: break;
    }
}

ROUTINE(crawfish_shove_begin) {
    set_obj16(g, OBJ_HITBOX, (uint16_t)CRAWFISH_SHOVE_BEGIN_DATA);
    uint8_t value = 0u;
    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
        value = 4u;
    } else {
        value = 0xFCu;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, value);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_DAMAGE, 6u);
    set_obj8(g, OBJ_STEP, 2u);
    add_obj8(g, OBJ_LAST_X, -1);
    collide_terrain(g);
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        player_held_by_boss(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_HEALTH, 1u);
    set_obj8(g, OBJ_VISIBLE, 0x81u);
    damage_player(g);
    set_obj8(g, OBJ_VISIBLE, 0u);
}

ROUTINE(crawfish_shove_push_player) {
    move_object_x(g);
    set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y));
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 3u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        player_release_grab(g);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_HEALTH, 1u);
        set_obj8(g, OBJ_VISIBLE, 0x81u);
        damage_player(g);
        set_obj8(g, OBJ_VISIBLE, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(crawfish_shot_remove) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, 0x37u, 8u);
    }
    switch (obj8(g, 0x37u)) {
    case 0u:
    case 2u:
    case 6u: crawfish_shot_remove_plain(g); break;
    case 4u:
    case 8u: crawfish_crawler_remove(g); break;
    default: break;
    }
}

ROUTINE(crawfish_shot_remove_plain) {
    remove_enemy(g);
}

ROUTINE(crawfish_crawler_remove) {
    spawn_explosion(g);
    remove_enemy(g);
}

ROUTINE(crawfish_crawler_meet_terrain) {
    set_a8(g, obj8(g, OBJ_TERRAIN_TOUCH));
    switch (obj8(g, 0x3Cu) & 6u) {
    case 0u: crawfish_crawler_climb_at_wall(g); break;
    case 2u: crawfish_crawler_turn_at_ceiling(g); break;
    default: break;
    }
}

ROUTINE(crawfish_crawler_climb_at_wall) {
    if (((uint8_t)g->a & 3u) == 0u) {
        return;
    }
    add_obj8(g, 0x3Cu, 1);
    add_obj8(g, 0x3Cu, 1);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 4u);
}

ROUTINE(crawfish_crawler_turn_at_ceiling) {
    if (((uint8_t)g->a & 4u) != 0u) {
        set_obj8(g, OBJ_X_SPEED + 1u, 0u);
        set_obj8(g, OBJ_Y_SPEED + 1u, 4u);
        return;
    }
    if (((uint8_t)g->a & 8u) == 0u) {
        return;
    }
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    set_obj8(g, OBJ_Y_SPEED + 1u, 0xFCu);
}
