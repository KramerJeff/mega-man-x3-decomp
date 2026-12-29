#include "weapons/common.h"

ROUTINE(update_charged_ray_splasher) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: charged_ray_splasher_start(g); break;
    case 0x02u: charged_ray_splasher_run(g); break;
    case 0x04u:
    case 0x06u: charged_ray_splasher_end(g); break;
    case 0x08u: charged_ray_splasher_end(g); break;
    case 0x0Au: charged_ray_splasher_remove(g); break;
    default: break;
    }
}

ROUTINE(charged_ray_splasher_start) {
    set_obj8(g, OBJ_STATE, 2u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    place_shot_above_player(g);
    set_obj8(g, OBJ_X_ACCEL, 0u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    set_obj8(g, 0x3Du, 0u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, 0x0300u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)CHARGED_RAY_SPLASHER_START_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)RAY_SPLASHER_START_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Du);
    g->a = (high_byte((uint16_t)RAY_SPLASHER_START_DATA) << 8) | 0u;
    set_anim(g);
}

ROUTINE(charged_ray_splasher_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: charged_ray_splasher_wait_for_arm(g); break;
    case 2u: charged_ray_splasher_rise(g); break;
    case 4u: charged_ray_splasher_fire(g); break;
    default: break;
    }
}

ROUTINE(charged_ray_splasher_wait_for_arm) {
    if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x70u) {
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

ROUTINE(charged_ray_splasher_rise) {
    step_anim(g);
    uint16_t second = g->y;
    move_brake_both_signed(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_Y_SPEED) | obj8(g, OBJ_Y_SPEED + 1u)) != 0u) {
        index = second;
    } else {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x37u, 0u);
        start_anim(g, 1u);
        index = (uint8_t)g->y;
    }
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        g->y = index;
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    g->y = index;
}

ROUTINE(charged_ray_splasher_fire) {
    add_obj8(g, 0x37u, 1);
    if (obj8(g, 0x37u) >= 0xB4u) {
        charged_ray_splasher_end(g);
        return;
    }
    if ((obj8(g, 0x37u) & 7u) == 0u) {
        charged_ray_splasher_spawn_ray(g);
    }
    step_anim(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(charged_ray_splasher_end) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    charged_ray_splasher_shatter(g);
}

ROUTINE(charged_ray_splasher_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}

ROUTINE(charged_ray_splasher_shatter) {
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0u);
    set_a8(g, 8u);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    spawn_shot_debris(g);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x3Fu);
    add_obj16(g, OBJ_X, -8);
    set_a8(g, 7u);
    spawn_shot_debris(g);
    set_ram8(g, 1u, 0xC0u);
    add_obj16(g, OBJ_X, 16);
    set_a8(g, 7u);
    spawn_shot_debris(g);
}

ROUTINE(charged_ray_splasher_spawn_ray) {
    find_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x + OBJ_TYPE, 0x1Cu);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_obj8(g, 0x3Du, (obj8(g, 0x3Du) + 1u) & 0x0Fu);
        set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x3Du) | 0x80u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
}
