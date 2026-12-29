#include "helpers.h"

ROUTINE(update_item_capsule) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: item_capsule_start(g); break;
    case 2u: item_capsule_run(g); break;
    case 4u: item_capsule_remove(g); break;
    case 6u: item_capsule_caught(g); break;
    case 8u: item_capsule_resume(g); break;
    case 0x0Au: item_capsule_stunned(g); break;
    default: break;
    }
}

ROUTINE(item_capsule_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    if (ram8(g, WRAM_REMATCHES_WON) != 0xFFu) {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
    } else {
        set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0xFEu);
    }
    set_obj8(g, OBJ_WEAKNESS, 2u);
    set_obj8(g, 0x35u, 1u);
    set_obj8(g, 0x37u, 2u);
    set_obj8(g, 0x36u, 8u);
    set_obj8(g, 0x38u, 0u);
    set_obj16(g, OBJ_X, 0x0370u);
    set_obj16(g, OBJ_Y, 0x047Fu);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ITEM_CAPSULE_START_DATA);
    g->a = (high_byte((uint16_t)ITEM_CAPSULE_START_DATA) << 8) | 0u;
    set_anim(g);
    draw_on_screen(g);
}

ROUTINE(item_capsule_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            item_capsule_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(item_capsule_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    item_capsule_run(g);
}

ROUTINE(item_capsule_unused_return) {
    (void)g;
}

ROUTINE(item_capsule_stunned) {
    run_enemy_stun(g);
}

ROUTINE(item_capsule_run) {
    uint16_t second_2 = g->y;
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | obj8(g, OBJ_GROUP));
    draw_on_screen(g);
    if (obj8(g, 0x38u) != 0u) {
        item_capsule_spawn_sparks(g);
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index = second_2;
    } else {
        item_capsule_blink_after_hit(g);
        if (!g->z) {
            index_2 = (uint8_t)g->y;
            g->y = index_2;
            return;
        }
        index = (uint8_t)g->y;
    }
    g->y = index;
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: item_capsule_check_hit(g); break;
    case 2u: item_capsule_break(g); break;
    default: break;
    }
    uint16_t second = g->y;
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        index_2 = (uint8_t)g->y;
    } else {
        item_capsule_check_empty(g);
        if (g->z) {
            index_2 = second;
        } else {
            item_capsule_clear_blocks(g);
            set_obj8(g, OBJ_SUB_STATE, 2u);
            set_obj8(g, 0x34u, 0x28u);
            index_2 = (uint8_t)g->y;
        }
    }
    g->y = index_2;
}

ROUTINE(item_capsule_remove) {
    remove_object(g);
}

ROUTINE(item_capsule_check_hit) {
    set_obj8(g, 0x35u, 1u);
    take_shot_hits(g);
    uint8_t index = 0u;
    if (g->z) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, 0x38u, 1u);
        set_obj8(g, 0x35u, 0x78u);
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
        item_capsule_hit_by_buster(g);
        if (!g->z) {
            index = (uint8_t)g->y;
        } else {
            item_capsule_hit_by_sabre(g);
            if (!g->z) {
                index = (uint8_t)g->y;
            } else {
                item_capsule_hit_by_weapon(g);
                index = (uint8_t)g->y;
            }
        }
    }
    g->y = index;
}

ROUTINE(item_capsule_break) {
    uint8_t index = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 3u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        item_capsule_spawn_blast(g);
        index = (uint8_t)g->y;
    }
    uint8_t index_2 = 0u;
    if ((ram8(g, WRAM_TASK_FRAMES) & 7u) != 0u) {
        index_2 = index;
    } else {
        item_capsule_spawn_blast(g);
        index_2 = (uint8_t)g->y;
    }
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    g->y = index_2;
}

ROUTINE(item_capsule_hit_by_buster) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 0u && ram8(g, WRAM_HIT_SHOT_TYPE) != 1u && ram8(g, WRAM_HIT_SHOT_TYPE) != 6u && ram8(g, WRAM_HIT_SHOT_TYPE) != 0x0Au) {
        g->z = true;
        return;
    }
    item_capsule_drop_random_item(g);
    g->z = false;
}

ROUTINE(item_capsule_hit_by_sabre) {
    if (ram8(g, WRAM_HIT_SHOT_TYPE) != 2u && ram8(g, WRAM_HIT_SHOT_TYPE) != 4u && ram8(g, WRAM_HIT_SHOT_TYPE) != 5u) {
        g->z = true;
        return;
    }
    set_obj8(g, 0x37u, 0u);
    item_capsule_spawn_extra_life(g);
    g->z = false;
}

ROUTINE(item_capsule_hit_by_weapon) {
    add_obj8(g, 0x37u, -1);
    random(g);
    uint8_t index = 0u;
    if (((uint8_t)g->a & 0x0Fu) >= 0x0Cu) {
        g->y = 0u;
        item_capsule_spawn_weapon_energy(g);
        index = (uint8_t)g->y;
    } else {
        g->y = 0u;
        item_capsule_spawn_health(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(item_capsule_blink_after_hit) {
    add_obj8(g, 0x35u, -1);
    if (obj8(g, 0x35u) == 0u) {
        g->z = true;
        return;
    }
    uint8_t weakness = obj8(g, OBJ_WEAKNESS);
    set_obj8(g, OBJ_WEAKNESS, 1u);
    take_shot_hits(g);
    set_obj8(g, OBJ_WEAKNESS, weakness);
    if ((obj8(g, 0x35u) & 1u) == 0u) {
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    g->z = false;
}

ROUTINE(item_capsule_drop_random_item) {
    random(g);
    if (((uint8_t)g->a & 0x0Fu) < 3u) {
        add_obj8(g, 0x36u, -1);
        g->y = 1u;
        item_capsule_spawn_weapon_energy(g);
        return;
    }
    if (((uint8_t)g->a & 0x0Fu) < 8u) {
        add_obj8(g, 0x36u, -1);
        g->y = 2u;
        item_capsule_spawn_health(g);
        return;
    }
    if (((uint8_t)g->a & 0x0Fu) < 0x0Cu) {
        add_obj8(g, 0x37u, -1);
        g->y = 0u;
        item_capsule_spawn_weapon_energy(g);
        return;
    }
    add_obj8(g, 0x37u, -1);
    g->y = 0u;
    item_capsule_spawn_health(g);
}

ROUTINE(item_capsule_spawn_weapon_energy) {
    uint16_t second = g->y;
    find_item_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 1u);
        set_near8(g, g->x + OBJ_PARAM, second);
        item_capsule_throw_item(g);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(item_capsule_spawn_health) {
    uint16_t second = g->y;
    find_item_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 2u);
        set_near8(g, g->x + OBJ_PARAM, second);
        item_capsule_throw_item(g);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(item_capsule_spawn_extra_life) {
    uint16_t second = g->y;
    find_item_slot(g);
    uint16_t index = 0u;
    if (!g->z) {
        index = second;
    } else {
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_TYPE, 4u);
        item_capsule_throw_item(g);
        index = g->y;
    }
    g->y = (uint8_t)index;
}

ROUTINE(item_capsule_throw_item) {
    uint16_t slot = g->x;
    set_near16(g, slot + OBJ_X, obj16(g, OBJ_X));
    set_near16(g, slot + OBJ_Y, obj16(g, OBJ_Y) - 0x0020u);
    direction_to_player(g);
    uint16_t value = 0u;
    if ((int16_t)(g->a - 0x0010u) >= 0) {
        value = 0xFF80u;
    } else {
        value = 0x0080u;
    }
    set_near16(g, slot + OBJ_X_SPEED, value);
    set_near16(g, slot + OBJ_Y_SPEED, 0xFF00u);
    set_near8(g, slot + OBJ_Y_ACCEL, 0x40u);
}

ROUTINE(item_capsule_check_empty) {
    if (obj8(g, 0x36u) != 0u && obj8(g, 0x37u) != 0u) {
        g->z = true;
        return;
    }
    g->z = false;
}

ROUTINE(item_capsule_spawn_blast) {
    random(g);
    uint8_t value = ((uint8_t)g->a & 7u) << 1;
    g->a = rom16(g, ITEM_CAPSULE_SPAWN_BLAST_DATA + value);
    spawn_blast_at_offset(g);
    g->y = value;
}

ROUTINE(item_capsule_spawn_sparks) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if ((ram8(g, WRAM_FRAME_COUNTER) & 7u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        find_effect_slot(g);
        uint16_t slot = g->x;
        if (g->z) {
            set_near8(g, slot, near8(g, slot) + 1u);
            set_near8(g, slot + OBJ_TYPE, 9u);
            set_near8(g, slot + OBJ_PARAM, 0x80u);
            set_near8(g, slot + OBJ_SPAWN_FLAG, obj8(g, OBJ_ATTR) & 0x40u);
            random(g);
            uint16_t value_4 = ((uint8_t)g->a & 0x1Fu) >> 1;
            uint16_t value = 0u;
            if (((uint8_t)g->a & 1u) == 0u) {
                value = value_4;
            } else {
                uint16_t value_3 = 0u - value_4;
                value = value_3;
            }
            set_near16(g, slot + OBJ_X, value + obj16(g, OBJ_X));
            random(g);
            uint16_t value_6 = ((uint8_t)g->a & 0x0Fu) >> 1;
            uint16_t value_2 = 0u;
            if (((uint8_t)g->a & 1u) == 0u) {
                value_2 = value_6;
            } else {
                uint16_t value_5 = 0u - value_6;
                value_2 = value_5;
            }
            set_near16(g, slot + OBJ_Y, value_2 + obj16(g, OBJ_Y));
        }
        index = second;
    }
    g->y = index;
}

ROUTINE(item_capsule_clear_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 8u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0010u);
    set_a8(g, 1u);
    change_blocks_at(g);
}
