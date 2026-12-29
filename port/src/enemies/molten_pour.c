#include "helpers.h"

ROUTINE(update_molten_pour) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: molten_pour_start(g); break;
    case 2u: molten_pour_run(g); break;
    case 4u: molten_pour_remove(g); break;
    case 6u: molten_pour_caught(g); break;
    case 8u: molten_pour_resume(g); break;
    case 0x0Au: molten_pour_stunned(g); break;
    default: break;
    }
}

ROUTINE(molten_pour_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    start_anim(g, 0u);
    set_obj8(g, OBJ_HEALTH, 0x10u);
    set_obj8(g, OBJ_DAMAGE, 0u);
    set_obj8(g, 0x3Bu, 0u);
    set_obj16(g, 0x39u, obj16(g, OBJ_Y));
    set_obj16(g, 0x3Eu, obj16(g, OBJ_Y));
    set_obj16(g, 0x3Cu, obj16(g, OBJ_X));
    set_obj16(g, OBJ_Y_SPEED, 0xFC00u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)MOLTEN_POUR_START_DATA);
}

ROUTINE(molten_pour_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            molten_pour_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(molten_pour_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    molten_pour_run(g);
}

ROUTINE(molten_pour_stunned) {
    run_enemy_stun(g);
}

ROUTINE(molten_pour_run) {
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) != 0u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: molten_pour_drip_begin(g); break;
        case 2u: molten_pour_drip(g); break;
        case 4u: molten_pour_swell(g); break;
        case 6u: molten_pour_fall(g); break;
        case 8u: molten_pour_splash(g); break;
        case 0x0Au: molten_pour_rest(g); break;
        default: break;
        }
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(molten_pour_remove) {
    remove_and_respawn(g);
}

ROUTINE(molten_pour_drip_begin) {
    set_obj8(g, 0x36u, 0u);
    set_obj8(g, 0x37u, 6u);
    set_obj8(g, 0x35u, 0u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(molten_pour_drip) {
    add_obj8(g, 0x36u, -1);
    uint8_t index = 0u;
    if ((obj8(g, 0x36u) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, 0x37u, -1);
        if ((obj8(g, 0x37u) & 0x80u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            start_anim(g, 1u);
            return;
        }
        set_obj8(g, 0x36u, 0x0Au);
        uint8_t value = 0u;
        if (obj8(g, 0x35u) != 0u) {
            set_obj8(g, 0x35u, 0u);
            value = 6u;
        } else {
            set_obj8(g, 0x35u, 1u);
            value = 5u;
        }
        set_obj8(g, 0x38u, value);
        molten_pour_spawn_drip(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(molten_pour_swell) {
    step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, OBJ_LAYER, 2u);
        start_anim(g, 2u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(molten_pour_fall) {
    step_anim(g);
    move_object_y(g);
    collide_terrain(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TERRAIN_TOUCH) & 4u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        molten_pour_spawn_splash_base(g);
        set_obj8(g, OBJ_SUB_STATE, 8u);
        set_obj8(g, 0x37u, 6u);
        set_obj8(g, 0x35u, 0u);
        start_anim(g, 3u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)MOLTEN_POUR_FALL_DATA);
        index = (uint8_t)g->y;
    }
    g->y = index;
    molten_pour_carry_player_down(g);
}

ROUTINE(molten_pour_splash) {
    step_anim(g);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x3Bu, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        set_obj8(g, 0x36u, 0x60u);
        start_anim(g, 0u);
        set_obj16(g, OBJ_Y, obj16(g, 0x3Eu));
        set_obj16(g, OBJ_X, obj16(g, 0x3Cu));
        index = (uint8_t)g->y;
    }
    g->y = index;
    molten_pour_hold_player_at_splash(g);
    molten_pour_spawn_splash_debris(g);
}

ROUTINE(molten_pour_rest) {
    add_obj8(g, 0x36u, -1);
    if (obj8(g, 0x36u) == 0u) {
        set_obj8(g, OBJ_STATE, 0u);
    }
}

ROUTINE(molten_pour_spawn_drip) {
    uint16_t second = g->y;
    find_effect_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x15u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_GROUP));
        set_near8(g, g->x + OBJ_PARAM, 0u);
        set_near8(g, g->x + OBJ_ANIM_FLAGS, obj8(g, 0x38u));
        set_near8(g, g->x + OBJ_SUB_STATE, 2u);
        set_near8(g, g->x + OBJ_STEP, rom8(g, MOLTEN_POUR_SPAWN_DRIP_STEP + obj8(g, OBJ_PARAM)));
        set_near8(g, g->x + OBJ_X_ACCEL, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X) + rom16(g, MOLTEN_POUR_SPAWN_DRIP_DATA + ((obj8(g, 0x35u) << 1) & 0x0Fu)));
        set_near16(g, g->x + OBJ_Y, (obj16(g, OBJ_Y) - 0x0020u) + rom16(g, MOLTEN_POUR_SPAWN_DRIP_DATA + ((obj8(g, 0x35u) << 1) & 0x0Fu)));
        set_near16(g, g->x + OBJ_X_SPEED, 0u);
        set_ram16(g, 0x1CD90u, g->dp);
        index = (obj8(g, 0x35u) << 1) & 0x0Fu;
    }
    g->y = (uint8_t)index;
}

ROUTINE(molten_pour_spawn_splash_base) {
    find_effect_slot(g);
    uint16_t value = 0u;
    if (!g->z) {
        value = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x16u);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, 4u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
        value = g->dp;
    }
    g->a = value;
}

ROUTINE(molten_pour_carry_player_down) {
    hurt_player_on_touch(g);
    if (!g->z) {
        set_ram16(g, WRAM_PLAYER_Y, (obj16(g, OBJ_Y) - obj16(g, 0x39u)) + ram16(g, WRAM_PLAYER_Y));
        set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_X));
    }
    set_obj16(g, 0x39u, obj16(g, OBJ_Y));
}

ROUTINE(molten_pour_hold_player_at_splash) {
    hurt_player_on_touch(g);
    if (!g->z) {
        set_ram16(g, WRAM_PLAYER_Y, obj16(g, OBJ_Y) + 0x0014u);
    }
}

ROUTINE(molten_pour_spawn_splash_debris) {
    add_obj8(g, 0x37u, -1);
    if ((obj8(g, 0x37u) & 0x80u) != 0u) {
        set_obj8(g, 0x37u, 0x10u);
        set_obj16(g, 0x39u, obj16(g, OBJ_Y));
        add_obj16(g, OBJ_Y, 32);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 5u);
        spawn_debris_piece(g);
        set_a8(g, 6u);
        spawn_debris_piece(g);
        set_obj16(g, OBJ_Y, obj16(g, 0x39u));
    }
}
