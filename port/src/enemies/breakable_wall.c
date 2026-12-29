#include "helpers.h"

ROUTINE(update_breakable_wall) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: breakable_wall_start(g); break;
    case 2u: breakable_wall_run(g); break;
    case 4u: breakable_wall_remove(g); break;
    case 6u:
    case 8u: breakable_wall_resume(g); break;
    case 0x0Au: breakable_wall_stunned(g); break;
    default: break;
    }
}

ROUTINE(breakable_wall_start) {
    uint16_t second = g->y;
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | 0x30u);
    set_obj16(g, 0x34u, (obj8(g, OBJ_PARAM) << 4) + (uint16_t)BREAKABLE_WALL_START_DATA);
    set_obj16(g, OBJ_X, near16(g, obj16(g, 0x34u)));
    set_obj16(g, OBJ_Y, near16(g, obj16(g, 0x34u) + OBJ_SUB_STATE));
    set_obj16(g, 0x3Au, near16(g, obj16(g, 0x34u) + OBJ_X_SUB));
    set_obj16(g, 0x3Cu, near16(g, obj16(g, 0x34u) + OBJ_VISIBLE));
    set_obj8(g, 0x37u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, 0x38u, near8(g, obj16(g, 0x34u) + OBJ_PARAM));
    g->y = (uint8_t)second;
    breakable_wall_open_if_broken(g);
}

ROUTINE(breakable_wall_stunned) {
    run_enemy_stun(g);
}

ROUTINE(breakable_wall_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    breakable_wall_run(g);
}

ROUTINE(breakable_wall_run) {
    uint16_t second = g->y;
    draw_on_screen(g);
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    uint8_t index_3 = 0u;
    if ((obj8(g, 0x3Au) | obj8(g, 0x3Bu)) != 0u) {
        set_obj8(g, OBJ_WEAKNESS, obj8(g, 0x37u));
        set_obj16(g, OBJ_HITBOX, obj16(g, 0x3Au));
        take_shot_hits(g);
        if (g->z) {
            if ((obj8(g, 0x3Cu) | obj8(g, 0x3Du)) == 0u) {
                index_3 = (uint8_t)g->y;
            } else {
                index_2 = (uint8_t)g->y;
                set_obj8(g, OBJ_WEAKNESS, 0x0Fu);
                set_obj16(g, OBJ_HITBOX, obj16(g, 0x3Cu));
                g->y = index_2;
                take_shot_hits(g);
                if (g->z) {
                    index_3 = (uint8_t)g->y;
                } else if (g->v) {
                    index_3 = (uint8_t)g->y;
                } else {
                    if (g->n) {
                        index = (uint8_t)g->y;
                        set_obj8(g, OBJ_STATE, 4u);
                        set_obj8(g, OBJ_SUB_STATE, 0u);
                        g->y = index;
                        return;
                    }
                    index_3 = (uint8_t)g->y;
                }
            }
        } else if (g->v) {
            index_3 = (uint8_t)g->y;
        } else {
            if (g->n) {
                index = (uint8_t)g->y;
                set_obj8(g, OBJ_STATE, 4u);
                set_obj8(g, OBJ_SUB_STATE, 0u);
                g->y = index;
                return;
            }
            index_3 = (uint8_t)g->y;
        }
        set_obj8(g, OBJ_VISIBLE, 0u);
        g->y = index_3;
        return;
    }
    index_2 = second;
    set_obj8(g, OBJ_WEAKNESS, 0x0Fu);
    set_obj16(g, OBJ_HITBOX, obj16(g, 0x3Cu));
    g->y = index_2;
    take_shot_hits(g);
    if (g->z) {
        index_3 = (uint8_t)g->y;
    } else if (g->v) {
        index_3 = (uint8_t)g->y;
    } else {
        if (g->n) {
            index = (uint8_t)g->y;
            set_obj8(g, OBJ_STATE, 4u);
            set_obj8(g, OBJ_SUB_STATE, 0u);
            g->y = index;
            return;
        }
        index_3 = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
    g->y = index_3;
}

ROUTINE(breakable_wall_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        add_obj8(g, 0x36u, -1);
        if (obj8(g, 0x36u) != 0u) {
            return;
        }
        breakable_wall_open_if_broken(g);
        breakable_wall_spawn_debris(g);
        remove_object(g);
        return;
    }
    set_ram16(g, WRAM_STAGE_KEPT_FLAGS, ram16(g, WRAM_STAGE_KEPT_FLAGS) | near16(g, obj16(g, 0x34u) + OBJ_SPAWN_FLAG));
    add_obj8(g, OBJ_SUB_STATE, 1);
    set_obj8(g, 0x36u, 4u);
    set_a8(g, 0x1Eu);
    g->x = 1u;
    g->y = 1u;
    start_shake_y_with(g);
    breakable_wall_spawn_blasts(g);
}

ROUTINE(breakable_wall_spawn_blasts) {
    uint16_t second = g->y;
    uint8_t index = obj8(g, 0x38u) & 0x7Fu;
    while (rom16(g, BREAKABLE_WALL_SPAWN_BLASTS_DATA + index) != 0u) {
        g->a = rom16(g, BREAKABLE_WALL_SPAWN_BLASTS_DATA + index);
        spawn_blast_at_offset(g);
        index = index + 2u;
    }
    g->y = (uint8_t)second;
}

ROUTINE(breakable_wall_open_if_broken) {
    uint16_t value_2 = ram16(g, WRAM_STAGE_KEPT_FLAGS) & near16(g, obj16(g, 0x34u) + OBJ_SPAWN_FLAG);
    uint16_t value = 0u;
    if (value_2 == 0u) {
        value = value_2;
    } else {
        set_ram16(g, 0x002Cu, obj16(g, OBJ_X) + near16(g, obj16(g, 0x34u) + OBJ_X + 1u));
        set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) + near16(g, obj16(g, 0x34u) + OBJ_Y));
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 1u);
        set_a8(g, near8(g, obj16(g, 0x34u) + OBJ_TYPE));
        change_blocks_at(g);
        value = g->a;
    }
    g->a = value;
}

ROUTINE(breakable_wall_spawn_debris) {
    if ((obj8(g, 0x80u) & obj8(g, 0x38u)) != 0u) {
        set_obj8(g, OBJ_LAYER, 6u);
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
        set_obj8(g, OBJ_LAYER, 0x0Cu);
    }
}
