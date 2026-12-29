#include "helpers.h"

ROUTINE(update_acid_drop) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: acid_drop_start(g); break;
    case 2u: acid_drop_run(g); break;
    case 4u:
    case 6u:
    case 8u: acid_drop_hit(g); break;
    case 0x0Au: acid_drop_remove(g); break;
    default: break;
    }
}

ROUTINE(acid_drop_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    if ((obj16(g, OBJ_GROUP) & 0x4000u) == 0u) {
        set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_X_SPEED));
    }
    set_obj16(g, OBJ_Y_ACCEL, 0x0030u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)ACID_DROP_START_DATA);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)ACID_BURST_THROW_DATA);
    set_obj8(g, OBJ_SPRITE_SET, 5u);
    g->a = (high_byte((uint16_t)ACID_BURST_THROW_DATA) << 8) | 4u;
    set_anim(g);
    load_frame_tiles(g);
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}

ROUTINE(acid_drop_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: acid_drop_fall(g); break;
    case 2u: acid_drop_splash(g); break;
    default: break;
    }
}

ROUTINE(acid_drop_fall) {
    uint16_t second = g->y;
    if (obj8(g, OBJ_INVULNERABLE) != 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
    }
    move_brake_both(g);
    if (((uint8_t)(0xFAu - obj8(g, OBJ_Y_SPEED + 1u)) & 0x80u) == 0u) {
        set_obj8(g, OBJ_Y_SPEED + 1u, 0xFAu);
    }
    uint8_t index = 0u;
    uint8_t index_2 = 0u;
    if (obj8(g, 0x39u) == 0u) {
        probe_terrain_long(g);
        if ((uint8_t)g->a != 0x0Eu && (uint8_t)g->a != 0x0Du) {
            if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) == 0u) {
                index = (uint8_t)g->y;
            } else {
                collide_terrain(g);
                if (obj8(g, OBJ_TERRAIN_TOUCH) != 0u) {
                    add_obj8(g, OBJ_SUB_STATE, 1);
                    add_obj8(g, OBJ_SUB_STATE, 1);
                    set_obj8(g, OBJ_INVULNERABLE, 1u);
                    start_anim(g, 5u);
                    index_2 = (uint8_t)g->y;
                    draw_on_screen(g);
                    if (obj8(g, OBJ_VISIBLE) == 0u) {
                        set_obj8(g, OBJ_STATE, 0x0Au);
                    }
                    g->y = index_2;
                    return;
                }
                index = (uint8_t)g->y;
            }
            g->y = index;
            step_anim(g);
            load_frame_tiles(g);
            index_2 = (uint8_t)g->y;
            draw_on_screen(g);
            if (obj8(g, OBJ_VISIBLE) == 0u) {
                set_obj8(g, OBJ_STATE, 0x0Au);
            }
            g->y = index_2;
            return;
        }
        add_obj8(g, OBJ_SUB_STATE, 1);
        add_obj8(g, OBJ_SUB_STATE, 1);
        set_obj8(g, OBJ_INVULNERABLE, 1u);
        start_anim(g, 5u);
        index_2 = (uint8_t)g->y;
        draw_on_screen(g);
        if (obj8(g, OBJ_VISIBLE) == 0u) {
            set_obj8(g, OBJ_STATE, 0x0Au);
        }
        g->y = index_2;
        return;
    }
    add_obj8(g, 0x39u, -1);
    index = second;
    g->y = index;
    step_anim(g);
    load_frame_tiles(g);
    index_2 = (uint8_t)g->y;
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    g->y = index_2;
}

ROUTINE(acid_drop_hit) {
    set_obj8(g, OBJ_SUB_STATE, 4u);
    set_obj8(g, 0x3Au, 2u);
    set_obj8(g, 0x3Bu, 0u);
    acid_drop_splash(g);
}

ROUTINE(acid_drop_splash) {
    step_anim(g);
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u && obj8(g, OBJ_ANIM_TIMER) == 1u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
    draw_on_screen(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 0x0Au);
    }
}
