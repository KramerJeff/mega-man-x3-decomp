#include "helpers.h"

ROUTINE(update_spiked_ceiling) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: spiked_ceiling_start(g); break;
    case 2u: spiked_ceiling_run(g); break;
    case 4u: spiked_ceiling_remove(g); break;
    case 6u: spiked_ceiling_caught(g); break;
    case 8u: spiked_ceiling_resume(g); break;
    case 0x0Au: spiked_ceiling_stunned(g); break;
    default: break;
    }
}

ROUTINE(spiked_ceiling_start) {
    init_object(g);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_ATTR, 0x29u);
    set_obj8(g, OBJ_GROUP, 0x29u);
    switch ((uint8_t)(obj8(g, OBJ_PARAM) << 1)) {
    case 0u: spiked_ceiling_start_machine(g); break;
    case 2u:
    case 4u:
    case 6u: spiked_ceiling_start_piece(g); break;
    default: break;
    }
}

ROUTINE(spiked_ceiling_start_machine) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_HEALTH, 0x30u);
    set_obj8(g, OBJ_DAMAGE, 3u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFDu);
    set_obj16(g, OBJ_X, 0x0BD0u);
    set_obj16(g, OBJ_Y, 0x02A8u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SPIKED_CEILING_START_MACHINE_DATA);
    g->a = (high_byte((uint16_t)SPIKED_CEILING_START_MACHINE_DATA) << 8) | 0u;
    set_anim(g);
    g->y = 1u;
    spiked_ceiling_spawn_piece(g);
    g->y = 2u;
    spiked_ceiling_spawn_piece(g);
    g->y = 3u;
    spiked_ceiling_spawn_piece(g);
}

ROUTINE(spiked_ceiling_start_piece) {
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, 0x36u, 9u);
    set_ram8(g, WRAM_SCENE_VARS + 5u, 9u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 1u);
    set_obj16(g, OBJ_X, rom16(g, SPIKED_CEILING_START_PIECE_DATA + (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1)));
    set_obj16(g, OBJ_Y, 0x0228u);
    set_obj16(g, 0x34u, 0x012Cu);
    g->y = (uint8_t)((obj8(g, OBJ_PARAM) - 1u) << 1);
}

ROUTINE(spiked_ceiling_caught) {
    set_obj8(g, OBJ_STATE, 2u);
    spiked_ceiling_run(g);
}

ROUTINE(spiked_ceiling_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    spiked_ceiling_run(g);
}

ROUTINE(spiked_ceiling_stunned) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    run_enemy_stun(g);
}

ROUTINE(spiked_ceiling_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: spiked_ceiling_run_machine(g); break;
    case 2u: spiked_ceiling_lower_piece(g); break;
    default: break;
    }
    uint8_t index = 0u;
    if (obj8(g, OBJ_PARAM) != 0u) {
        index = (uint8_t)g->y;
    } else {
        take_shot_hits(g);
        if (g->z) {
            index = (uint8_t)g->y;
        } else {
            if (g->n) {
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(spiked_ceiling_die) {
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
}

ROUTINE(spiked_ceiling_remove) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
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
        spiked_ceiling_spawn_blasts(g);
    }
    remove_object(g);
}

ROUTINE(spiked_ceiling_run_machine) {
    step_anim(g);
    set_obj8(g, OBJ_CONTACT, 0x80u);
    set_a8(g, 0x80u);
    push_player_out(g);
    if ((ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 2u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
    }
}

ROUTINE(spiked_ceiling_lower_piece) {
    uint16_t index_2 = 0u;
    if (near8(g, obj16(g, 0x3Eu)) == 0u) {
        index_2 = g->y;
    } else {
        if (near8(g, obj16(g, 0x3Eu) + OBJ_STATE) != 4u) {
            add_obj16(g, 0x34u, -1);
            uint8_t index = 0u;
            if (obj16(g, 0x34u) != 0u) {
                index = (uint8_t)g->y;
            } else {
                set_obj16(g, 0x34u, 0x012Cu);
                spiked_ceiling_draw_blocks(g);
                add_ram8(g, WRAM_PLAYER_LAST_X, 1);
                play_sound_centred(g, 0x49u);
                set_a8(g, 0x10u);
                start_shake_y(g);
                add_obj8(g, 0x36u, -1);
                if (obj8(g, 0x36u) == 0u) {
                    index_2 = g->y;
                    set_obj8(g, OBJ_STATE, 4u);
                    set_obj8(g, OBJ_SUB_STATE, 4u);
                    g->y = (uint8_t)index_2;
                    return;
                }
                set_ram8(g, WRAM_SCENE_VARS + 5u, obj8(g, 0x36u));
                add_obj16(g, OBJ_Y, 16);
                index = (uint8_t)g->y;
            }
            g->y = index;
            return;
        }
        index_2 = g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    set_obj8(g, OBJ_SUB_STATE, 4u);
    g->y = (uint8_t)index_2;
}

ROUTINE(spiked_ceiling_spawn_piece) {
    uint16_t second = g->y;
    find_enemy_slot(g);
    if (g->z) {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 0x3Eu);
        set_near8(g, g->x + OBJ_PARAM, second);
        set_near16(g, g->x + 0x3Eu, g->dp);
        set_obj16(g, 0x3Eu, g->x);
    }
    g->y = (uint8_t)second;
}

ROUTINE(spiked_ceiling_draw_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0048u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0020u);
    set_a8(g, 9u);
    change_blocks_at(g);
}

ROUTINE(spiked_ceiling_spawn_blasts) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    while (rom16(g, SPIKED_CEILING_SPAWN_BLASTS_DATA + index) != 0u) {
        g->a = rom16(g, SPIKED_CEILING_SPAWN_BLASTS_DATA + index);
        spawn_blast_at_offset(g);
        index = index + 2u;
    }
    g->y = (uint8_t)second;
}
