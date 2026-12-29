#include "helpers.h"

ROUTINE(update_sabre_wave) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: sabre_wave_start(g); break;
    case 2u: sabre_wave_run(g); break;
    case 4u: sabre_wave_deflected(g); break;
    case 6u: sabre_wave_pierce(g); break;
    case 8u: sabre_wave_hit(g); break;
    case 0x0Au: sabre_wave_remove(g); break;
    default: break;
    }
}

ROUTINE(sabre_wave_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, 1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, 1);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj8(g, 0x3Au, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)SABRE_WAVE_START_DATA);
    g->a = 0xF800u;
    negate_if_mirrored(g);
    set_obj16(g, OBJ_X_SPEED, g->a);
    set_obj16(g, OBJ_Y_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)SABRE_WAVE_START_DATA_2);
    set_obj8(g, OBJ_SPRITE_SET, 0x4Fu);
    g->a = (high_byte((uint16_t)SABRE_WAVE_START_DATA_2) << 8) | 0x0Eu;
    set_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(sabre_wave_pierce) {
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    sabre_wave_run(g);
}

ROUTINE(sabre_wave_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: sabre_wave_fly(g); break;
    case 2u: sabre_wave_wait(g); break;
    case 4u: sabre_wave_cut_enemy(g); break;
    default: break;
    }
}

ROUTINE(sabre_wave_fly) {
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        return;
    }
    move_object_x(g);
    step_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
}

ROUTINE(sabre_wave_wait) {
    add_obj8(g, 0x37u, -1);
    if (obj8(g, 0x37u) == 0u) {
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, 0x37u, 4u);
    }
}

ROUTINE(sabre_wave_cut_enemy) {
    if (near8(g, obj16(g, 0x38u)) != 0u && near8(g, obj16(g, 0x38u) + OBJ_HEALTH) != 0u && near8(g, obj16(g, 0x38u) + OBJ_VISIBLE) != 0u) {
        step_anim(g);
        load_frame_tiles(g);
        uint16_t index = 0u;
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x40u) == 0u) {
            index = obj16(g, 0x38u);
        } else {
            if (near8(g, obj16(g, 0x38u)) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                return;
            }
            if (near8(g, obj16(g, 0x38u) + OBJ_STATE) != 0x0Au) {
                index = obj16(g, 0x38u);
            } else {
                set_near8(g, obj16(g, 0x38u) + OBJ_HEALTH, near8(g, obj16(g, 0x38u) + OBJ_HEALTH) | 0x40u);
                index = obj16(g, 0x38u);
            }
        }
        set_obj16(g, OBJ_X, near16(g, index + OBJ_X));
        set_obj16(g, OBJ_Y, near16(g, index + OBJ_Y));
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
            add_obj8(g, 0x37u, -1);
            if (obj8(g, 0x37u) != 0u) {
                if ((uint8_t)(obj8(g, 0x37u) - 1u) != 0u && (uint8_t)(obj8(g, 0x37u) - 2u) == 0u) {
                    set_obj8(g, OBJ_ATTR, (obj8(g, OBJ_ATTR) ^ 0x40u) | 0x80u);
                } else {
                    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) ^ 0x40u);
                }
            } else {
                set_obj8(g, OBJ_STATE, 0x0Au);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                set_near8(g, index + 0x33u, 0u);
            }
        }
        draw_on_screen(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
}

ROUTINE(sabre_wave_hit) {
    add_obj8(g, OBJ_TYPE, 1);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 2u);
    set_obj8(g, 0x37u, 0x0Eu);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    start_anim(g, 0x10u);
    load_frame_tiles(g);
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, 0x88u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, 2u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, 0x33u));
        set_near16(g, g->x + OBJ_Y, obj16(g, 0x35u));
        g->y = 0x0024u;
        queue_uploads_long(g);
    }
}

ROUTINE(sabre_wave_deflected) {
    set_obj8(g, OBJ_STATE, 0x0Au);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    find_effect_slot(g);
    if (g->z) {
        set_near8(g, g->x, 0x88u);
        set_near8(g, g->x + OBJ_TYPE, 0x10u);
        set_near8(g, g->x + OBJ_PARAM, 2u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_TILE_BASE, 0u);
        set_near16(g, g->x + OBJ_X, obj16(g, 0x33u));
        set_near16(g, g->x + OBJ_Y, obj16(g, 0x35u));
        g->y = 0x0024u;
        queue_uploads_long(g);
    }
}

ROUTINE(sabre_wave_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_PLAYER_BIG_SHOT_COUNT, -1);
    remove_enemy(g);
}
