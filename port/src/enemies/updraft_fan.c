#include "helpers.h"

ROUTINE(update_updraft_fan) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: updraft_fan_start(g); break;
    case 2u: updraft_fan_run(g); break;
    case 4u: updraft_fan_remove(g); break;
    case 6u:
    case 8u: updraft_fan_resume(g); break;
    case 0x0Au: updraft_fan_stunned(g); break;
    default: break;
    }
}

ROUTINE(updraft_fan_start) {
    uint16_t value = 0u;
    if ((int16_t)(ram16(g, WRAM_PLAYER_X) - 0x1138u) >= 0) {
        value = ram16(g, WRAM_PLAYER_X) - 0x1138u;
    } else {
        value = 0u - (ram16(g, WRAM_PLAYER_X) - 0x1138u);
    }
    uint8_t index = 0u;
    if ((int16_t)(value - 0x00A0u) >= 0) {
        index = (uint8_t)g->y;
    } else {
        init_object(g);
        set_obj8(g, OBJ_LAYER, 8u);
        set_obj8(g, OBJ_STATE, 2u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
        set_obj16(g, OBJ_X, 0x1138u);
        set_obj16(g, OBJ_Y, 0x0390u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)UPDRAFT_FAN_START_DATA);
        g->a = (high_byte((uint16_t)UPDRAFT_FAN_START_DATA) << 8) | 0u;
        set_anim(g);
        uint16_t second = g->y;
        set_obj8(g, 0x39u, 0x10u);
        set_obj8(g, 0x38u, 0xB4u);
        set_obj8(g, 0x35u, 5u);
        updraft_fan_spawn_ring(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(updraft_fan_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    updraft_fan_run(g);
}

ROUTINE(updraft_fan_stunned) {
    run_enemy_stun(g);
}

ROUTINE(updraft_fan_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        updraft_fan_spawn_ring(g);
        set_obj8(g, 0x35u, 6u);
    }
    draw_on_screen(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->n) {
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    updraft_fan_lift_player(g);
}

ROUTINE(updraft_fan_remove) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0u);
        spawn_own_debris(g);
        set_a8(g, 1u);
        spawn_own_debris(g);
        set_a8(g, 2u);
        spawn_own_debris(g);
        set_a8(g, 3u);
        spawn_own_debris(g);
        updraft_fan_explode(g);
        updraft_fan_clear_blocks(g);
        set_ram8(g, WRAM_SCENE_VARS, 1u);
        set_ram8(g, WRAM_PLAYER_JUMP_FROM_AIR, ram8(g, WRAM_PLAYER_JUMP_FROM_AIR) & 0xFEu);
        index = (uint8_t)g->y;
    }
    remove_object(g);
    g->y = index;
}

ROUTINE(updraft_fan_spawn_ring) {
    uint16_t second = g->y;
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x1Fu);
        set_near8(g, g->x + OBJ_TILE_BASE, obj8(g, OBJ_TILE_BASE));
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_SPRITE_SET, obj8(g, OBJ_SPRITE_SET));
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) - 8u);
        set_near16(g, g->x + OBJ_Y_ACCEL, g->dp);
    }
    g->y = (uint8_t)second;
}

ROUTINE(updraft_fan_clear_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0010u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0018u);
    set_a8(g, 8u);
    change_blocks_at(g);
}

ROUTINE(updraft_fan_lift_player) {
    if (((uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_PLAYER_Y)) & 0x8000u) == 0u) {
        uint16_t value = 0u;
        if (((uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X)) & 0x8000u) == 0u) {
            value = obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X);
        } else {
            value = 0u - (obj16(g, OBJ_X) - ram16(g, WRAM_PLAYER_X));
        }
        if ((int16_t)(value - 0x0020u) < 0) {
            add_ram16(g, WRAM_PLAYER_Y, -6);
            set_ram8(g, WRAM_PLAYER_JUMP_FROM_AIR, ram8(g, WRAM_PLAYER_JUMP_FROM_AIR) | 1u);
            return;
        }
    }
    set_ram8(g, WRAM_PLAYER_JUMP_FROM_AIR, ram8(g, WRAM_PLAYER_JUMP_FROM_AIR) & 0xFEu);
}

ROUTINE(updraft_fan_explode) {
    uint8_t index = 0u;
    while (rom16(g, UPDRAFT_FAN_EXPLODE_DATA + index) != 0u) {
        g->a = rom16(g, UPDRAFT_FAN_EXPLODE_DATA + index);
        spawn_blast_at_offset(g);
        index = index + 2u;
    }
}
