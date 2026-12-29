#include "effects/common.h"

#define PARTICLE_OWNER OBJ_SPAWN_FLAG
#define PARTICLE_TIME OBJ_X_ACCEL

static void follow_owner(Game *g) {
    uint16_t owner = obj16(g, PARTICLE_OWNER);
    set_obj16(g, OBJ_X, slot16(g, owner, 5u));
    set_obj16(g, OBJ_Y, slot16(g, owner, 8u));
    narrow_index(g);
}

static bool ended(Game *g) {
    return (obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u;
}

static void draw_then_step(Game *g) {
    draw_on_screen(g);
    step_anim(g);
}

static void remove_or_draw_then_step(Game *g) {
    if (ended(g)) {
        remove_object(g);
    } else {
        draw_then_step(g);
    }
}

ROUTINE(update_particle) {
    if (obj8(g, OBJ_STATE) != 0u) {
        switch (obj8(g, OBJ_SUB_STATE)) {
        case 0u: particle_once(g); break;
        case 2u: particle_hold(g); break;
        case 4u: particle_loop(g); break;
        case 6u: particle_hold_wide(g); break;
        case 8u: particle_timed_falling(g); break;
        case 0x0Au: particle_braking(g); break;
        case 0x0Cu: particle_switched(g); break;
        case 0x0Eu: particle_timed(g); break;
        case 0x10u: particle_once_moving(g); break;
        case 0x12u: particle_once_on_owner(g); break;
        case 0x14u: particle_once_with_owner(g); break;
        case 0x16u: particle_on_owner_until_told(g); break;
        case 0x18u: particle_once_tell_owner(g); break;
        case 0x1Au: particle_once_on_player(g); break;
        case 0x1Cu: particle_moving(g); break;
        case 0x1Eu: particle_switched_by_owner(g); break;
        case 0x20u: particle_with_own_tiles(g); break;
        default: break;
        }
        return;
    }
    add_obj8(g, OBJ_STATE, 1);
    uint8_t param = obj8(g, OBJ_PARAM);
    set_obj8(g, OBJ_PARAM, 0u);
    uint8_t value_2 = param << 2;
    uint8_t value = rom8(g, UPDATE_PARTICLE_DATA + value_2);
    if (value != 0xFFu) {
        set_ram8(g, 0x182FEu, 2u);
        set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x18200u + value));
        if ((obj8(g, OBJ_ATTR) & 0x0Eu) == 0u) {
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0x70u);
            set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) | (ram8(g, 0x18300u + value) & 0x0Fu));
        }
    }
    set_obj8(g, OBJ_LAYER, rom8(g, UPDATE_PARTICLE_DATA_4 + value_2));
    set_obj8(g, OBJ_SPRITE_SET, rom8(g, UPDATE_PARTICLE_DATA_2 + value_2));
    start_anim(g, rom8(g, UPDATE_PARTICLE_DATA_3 + value_2));
}

ROUTINE(particle_once) {
    if (ended(g)) {
        remove_object(g);
    } else {
        step_and_draw(g);
    }
}

ROUTINE(particle_hold) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}

ROUTINE(particle_loop) {
    step_and_draw(g);
}

ROUTINE(particle_hold_wide) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        index = (uint8_t)g->y;
    } else {
        step_anim(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_near_screen(g);
}

ROUTINE(particle_timed_falling) {
    check_far_off_screen(g);
    if (g->c || obj8(g, OBJ_STEP) == 0u) {
        remove_object(g);
        return;
    }
    add_obj8(g, OBJ_STEP, -1);
    step_anim(g);
    move_brake_both_signed(g);
    draw_on_screen(g);
}

ROUTINE(particle_braking) {
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    step_anim(g);
    move_brake_both(g);
    draw_on_screen(g);
}

static void switch_or_step(Game *g) {
    if (obj8(g, OBJ_PARAM) != 0u) {
        start_anim(g, obj8(g, OBJ_PARAM) & 0x7Fu);
        set_obj8(g, OBJ_PARAM, 0u);
    } else {
        step_anim(g);
    }
    if (obj8(g, OBJ_STEP) != 0u) {
        draw_on_screen(g);
    }
}

ROUTINE(particle_switched) {
    switch_or_step(g);
}

ROUTINE(particle_timed) {
    add_obj8(g, PARTICLE_TIME, -1);
    if (obj8(g, PARTICLE_TIME) == 0u) {
        remove_object(g);
    } else {
        step_and_draw(g);
    }
}

ROUTINE(particle_once_moving) {
    if (ended(g)) {
        remove_object(g);
        return;
    }
    step_anim(g);
    move_object(g);
    draw_on_screen(g);
}

ROUTINE(particle_once_on_owner) {
    follow_owner(g);
    remove_or_draw_then_step(g);
}

ROUTINE(particle_once_with_owner) {
    uint16_t owner = obj16(g, PARTICLE_OWNER);
    uint16_t x = (uint16_t)(slot16(g, owner, 5u) - slot16(g, owner, 0x22u) + obj16(g, OBJ_X));
    set_obj16(g, OBJ_X, x);
    uint16_t y = (uint16_t)(slot16(g, owner, 8u) - slot16(g, owner, 0x24u) + obj16(g, OBJ_Y));
    set_obj16(g, OBJ_Y, y);
    narrow_index(g);
    remove_or_draw_then_step(g);
}

ROUTINE(particle_on_owner_until_told) {
    if (obj8(g, OBJ_STEP) != 0u) {
        remove_object(g);
        return;
    }
    follow_owner(g);
    step_and_draw(g);
}

ROUTINE(particle_once_tell_owner) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        step_anim(g);
        draw_on_screen(g);
        return;
    }
    set_near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x36u, near8(g, obj16(g, OBJ_SPAWN_FLAG) + 0x36u) - 1u);
    g->y = (uint8_t)g->y;
    remove_object(g);
}

ROUTINE(particle_once_on_player) {
    if (ended(g)) {
        remove_object(g);
        return;
    }
    set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
    step_and_draw(g);
}

ROUTINE(particle_moving) {
    check_far_off_screen(g);
    if (g->c) {
        remove_object(g);
        return;
    }
    step_anim(g);
    move_object(g);
    draw_on_screen(g);
}

ROUTINE(particle_switched_by_owner) {
    g->x = obj16(g, PARTICLE_OWNER);
    if (slot8(g, g->x, 0u) == 0u) {
        remove_object(g);
        return;
    }
    narrow_index(g);
    switch_or_step(g);
}

ROUTINE(particle_with_own_tiles) {
    if (near8(g, obj16(g, OBJ_SPAWN_FLAG)) == 0u) {
        remove_object(g);
        return;
    }
    uint8_t index = 0u;
    if ((obj8(g, OBJ_TILE_SET) | obj8(g, OBJ_TILE_SET + 1u)) == 0u) {
        index = (uint8_t)g->y;
    } else if (obj8(g, OBJ_STEP) != 0u) {
        index = (uint8_t)g->y;
    } else {
        if (ram8(g, WRAM_VRAM_QUEUE_LOAD) != 0u) {
            g->y = (uint8_t)g->y;
            return;
        }
        g->y = (uint8_t)g->y;
        load_frame_tiles(g);
        add_obj8(g, OBJ_STEP, 1);
        index = (uint8_t)g->y;
    }
    g->y = index;
    draw_on_screen(g);
}
