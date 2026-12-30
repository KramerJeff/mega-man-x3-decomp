#include "helpers.h"

ROUTINE(update_sabre_slash) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sabre_slash_start(g); break;
    case 2u: sabre_slash_run(g); break;
    case 4u:
    case 6u:
    case 8u: sabre_slash_go_on(g); break;
    case 0x0Au: sabre_slash_remove(g); break;
    default: break;
    }
}

ROUTINE(sabre_slash_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Au, 0u);
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        set_obj8(g, OBJ_TILE_BASE, 0u);
    }
    set_obj8(g, OBJ_TILE_SET, rom8(g, SABRE_SLASH_START_DATA + (obj8(g, OBJ_PARAM) & 0x0Fu)));
    set_obj8(g, OBJ_TILE_SET + 1u, rom8(g, SABRE_SLASH_START_DATA + 1u + (obj8(g, OBJ_PARAM) & 0x0Fu)));
    set_obj8(g, OBJ_SPRITE_SET, ((obj8(g, OBJ_PARAM) & 0x0Fu) >> 1) + 0x4Fu);
    start_anim(g, obj8(g, 0x3Cu));
    load_frame_tiles(g);
    set_obj8(g, 0x3Bu, obj8(g, OBJ_FRAME_FLAGS));
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        sabre_slash_run(g);
        return;
    }
    play_sound_centred(g, 0x46u);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    set_a8(g, 0u);
    spend_weapon_energy_long(g);
    sabre_slash_run(g);
}

ROUTINE(sabre_slash_go_on) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    sabre_slash_run(g);
}

ROUTINE(sabre_slash_run) {
    uint16_t second_2 = g->y;
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u && ram8(g, WRAM_PLAYER_SUB_STATE) != 0x5Cu) {
        if (ram8(g, WRAM_PLAYER_SUB_STATE) != 0x5Eu) {
            set_obj8(g, OBJ_STATE, 0x0Au);
            set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, WRAM_PLAYER_ATTR) & 0x40u));
    }
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_INVULNERABLE, 0x0Au);
        return;
    }
    uint8_t value = obj8(g, 0x3Bu);
    set_obj8(g, 0x3Bu, obj8(g, OBJ_FRAME_FLAGS));
    if (obj8(g, OBJ_FRAME_FLAGS) != value && (obj8(g, OBJ_FRAME_FLAGS) & 0x40u) != 0u && (ram8(g, WRAM_ARMOUR) & 2u) != 0u) {
        spawn_sabre_wave(g);
        add_obj8(g, 0x3Au, 1);
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_PARAM) & 0x80u) != 0u) {
        index = second_2;
    } else if (ram8(g, WRAM_PLAYER_MUZZLE) == obj8(g, 0x3Cu)) {
        index = second_2;
    } else {
        set_obj8(g, 0x3Cu, ram8(g, WRAM_PLAYER_MUZZLE));
        start_anim(g, (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) + obj8(g, 0x3Cu));
        index = (uint8_t)g->y;
    }
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
    uint16_t second = g->y;
    sabre_slash_set_hitbox(g);
    uint16_t index_2 = 0u;
    if ((obj16(g, OBJ_TYPE) & 0x8000u) != 0u) {
        index_2 = 0x0CC8u;
    } else {
        index_2 = 0x09D8u;
    }
    set_obj16(g, OBJ_X, near16(g, index_2 + OBJ_X));
    set_obj16(g, OBJ_Y, near16(g, index_2 + OBJ_Y));
    g->y = (uint8_t)second;
    draw_on_screen(g);
}

ROUTINE(sabre_slash_remove) {
    if ((obj8(g, OBJ_PARAM) & 0x80u) == 0u) {
        add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
        add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    }
    remove_enemy(g);
}

ROUTINE(sabre_slash_set_hitbox) {
    set_obj8(g, OBJ_INVULNERABLE, obj8(g, OBJ_FRAME_FLAGS) & 0x10u);
    if (obj8(g, OBJ_INVULNERABLE) == 0u) {
        set_ram16(g, 0u, (obj8(g, OBJ_FRAME_FLAGS) & 0x0Fu) << 2);
        uint16_t value = 0u;
        if (obj8(g, OBJ_PARAM) == 0u) {
            if (ram16(g, WRAM_PLAYER_MUZZLE) != 0u) {
                value = (uint16_t)SABRE_SLASH_SET_HITBOX_DATA_2;
            } else {
                value = (uint16_t)SABRE_SLASH_SET_HITBOX_DATA;
            }
        } else if (ram16(g, WRAM_PLAYER_MUZZLE) != 0u) {
            value = (uint16_t)SABRE_SLASH_SET_HITBOX_DATA_4;
        } else {
            value = (uint16_t)SABRE_SLASH_SET_HITBOX_DATA_3;
        }
        set_obj16(g, OBJ_HITBOX, value + ram16(g, 0u));
    }
}

ROUTINE(shot_unused_return) {
    (void)g;
}

ROUTINE(spawn_sabre_wave) {
    uint16_t second = g->y;
    find_shot_slot(g);
    uint16_t value_2 = 0u;
    if (!g->z) {
        value_2 = g->a;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 4u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_LAYER, obj8(g, OBJ_LAYER));
        uint16_t value = 0u;
        if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
            value = 0xFFE0u;
        } else {
            value = 0x0020u;
        }
        set_near16(g, g->x + OBJ_X, value + obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
        value_2 = near16(g, g->x + OBJ_Y);
    }
    g->a = value_2;
    g->y = (uint8_t)second;
}
