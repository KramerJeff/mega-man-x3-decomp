#include "helpers.h"

ROUTINE(update_genjibo) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: genjibo_start(g); break;
    case 2u: genjibo_run(g); break;
    case 4u: genjibo_remove(g); break;
    default: break;
    }
}

ROUTINE(genjibo_start) {
    player_enter_door(g);
    set_ram8(g, WRAM_MESSAGE_FLAGS + 1u, ram8(g, WRAM_MESSAGE_FLAGS + 1u) | 1u);
    init_object(g);
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + 0x00A0u);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0020u);
    set_obj16(g, OBJ_Y_SPEED, 0xFE00u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_obj8(g, OBJ_STEP, 0u);
    set_obj8(g, 0x34u, 0x3Cu);
    set_ram8(g, 0x1CD90u, 0u);
    g->a = 0xFE00u;
    set_anim(g);
}

ROUTINE(genjibo_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: genjibo_wait(g); break;
    case 2u: genjibo_descend(g); break;
    case 4u: genjibo_slow_down(g); break;
    case 6u: genjibo_shine_beam(g); break;
    case 8u: genjibo_rise(g); break;
    case 0x0Au: genjibo_leave(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(genjibo_wait) {
    add_obj8(g, 0x34u, -1);
    if (obj8(g, 0x34u) == 0u) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
}

ROUTINE(genjibo_descend) {
    uint16_t second = g->y;
    move_object_y(g);
    uint8_t index = 0u;
    if (((uint16_t)((ram16(g, WRAM_CAMERA_Y) + 0x006Cu) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->a = (high_byte((uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x006Cu)) << 8) | 1u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(genjibo_slow_down) {
    uint16_t second = g->y;
    move_object_y(g);
    add_obj16(g, OBJ_Y_SPEED, 32);
    uint8_t index = 0u;
    if (obj16(g, OBJ_Y_SPEED) != 0u) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 6u);
        set_obj8(g, 0x35u, 0u);
        set_obj8(g, 0x34u, 0x3Cu);
        g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 2u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(genjibo_shine_beam) {
    uint16_t second = g->y;
    uint8_t index = 0u;
    if (obj8(g, 0x35u) != 0u) {
        if (obj8(g, 0x34u) == 0u) {
            start_anim(g, 2u);
            add_obj8(g, 0x35u, 1);
            set_obj8(g, OBJ_SUB_STATE, 8u);
            index = (uint8_t)g->y;
        } else {
            add_obj8(g, 0x34u, -1);
            if (obj8(g, 0x34u) == 0x5Au) {
                find_enemy_slot(g);
                if (g->z) {
                    set_near8(g, g->x, near8(g, g->x) + 1u);
                    set_near8(g, g->x + OBJ_TYPE, 0x4Fu);
                    set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
                    set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y) + 0x0020u);
                }
                g->y = (uint8_t)second;
                return;
            }
            index = (uint8_t)g->y;
        }
    } else {
        if (obj8(g, 0x34u) != 0u) {
            add_obj8(g, 0x34u, -1);
            return;
        }
        if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
            index = (uint8_t)g->y;
        } else {
            start_anim(g, 3u);
            add_obj8(g, 0x35u, 1);
            set_obj8(g, 0x34u, 0x78u);
            index = (uint8_t)g->y;
        }
    }
    g->y = index;
}

ROUTINE(genjibo_rise) {
    uint16_t second = g->y;
    move_object_y(g);
    add_obj16(g, OBJ_Y_SPEED, 32);
    uint8_t index = 0u;
    if (obj16(g, OBJ_Y_SPEED) != 0x0200u) {
        index = second;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 0x0Au);
        g->a = (high_byte(obj16(g, OBJ_Y_SPEED)) << 8) | 4u;
        set_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(genjibo_leave) {
    move_object_y(g);
    if (obj8(g, OBJ_VISIBLE) == 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(genjibo_remove) {
    remove_object(g);
}
