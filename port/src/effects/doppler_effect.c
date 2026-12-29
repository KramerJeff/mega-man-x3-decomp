#include "helpers.h"

ROUTINE(update_doppler_effect) {
    g->y = (uint8_t)g->y;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: doppler_effect_start(g); break;
    case 2u: doppler_effect_run(g); break;
    case 4u: doppler_effect_remove(g); break;
    default: break;
    }
}

ROUTINE(doppler_effect_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: doppler_coat_start(g); break;
    case 2u: doppler_shield_start(g); break;
    case 4u: doppler_charge_glow_start(g); break;
    default: break;
    }
}

ROUTINE(doppler_coat_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 0x10u);
    set_obj16(g, OBJ_X_SPEED, 0xFF00u);
    set_obj16(g, OBJ_Y_SPEED, 0x0200u);
    set_obj8(g, OBJ_Y_ACCEL, 0x20u);
    g->a = 0x0203u;
    set_anim(g);
}

ROUTINE(doppler_shield_start) {
    set_obj8(g, OBJ_LAYER, 4u);
    set_obj8(g, OBJ_STATE, 2u);
    add_obj8(g, OBJ_SPRITE_SET, 1);
    add_obj8(g, OBJ_ATTR, 1);
    add_obj8(g, OBJ_ATTR, 1);
    add_obj8(g, OBJ_Y, -32);
    set_obj8(g, OBJ_X_SPEED, 0u);
    set_obj8(g, OBJ_X_SPEED + 1u, 0u);
    start_anim(g, 0x0Fu);
}

ROUTINE(doppler_charge_glow_start) {
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, OBJ_STATE, 2u);
    add_obj8(g, OBJ_SPRITE_SET, 1);
    add_obj8(g, OBJ_ATTR, 1);
    add_obj8(g, OBJ_ATTR, 1);
    set_obj8(g, OBJ_STEP, 0u);
    start_anim(g, 7u);
}

ROUTINE(doppler_effect_run) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: doppler_coat_fly(g); break;
    case 2u: doppler_shield_run(g); break;
    case 4u: doppler_charge_glow_run(g); break;
    default: break;
    }
}

ROUTINE(doppler_coat_fly) {
    move_brake_both(g);
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj16(g, OBJ_X_SPEED, 32);
        if (obj16(g, OBJ_X_SPEED) == 0u) {
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        if ((ram8(g, WRAM_FRAME_COUNTER) & 1u) != 0u) {
            return;
        }
    } else {
        add_obj8(g, OBJ_STEP, -1);
    }
    draw_on_screen(g);
}

ROUTINE(doppler_shield_run) {
    if (ram8(g, WRAM_SCENE_VARS + 1u) == 4u) {
        set_obj8(g, OBJ_STATE, ram8(g, WRAM_SCENE_VARS + 1u));
        return;
    }
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: doppler_shield_form(g); break;
    case 2u: doppler_shield_hold(g); break;
    case 4u: doppler_shield_vanish(g); break;
    default: break;
    }
    draw_on_screen(g);
    step_anim(g);
}

ROUTINE(doppler_shield_form) {
    uint8_t index = 0u;
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        start_anim(g, 0x10u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(doppler_shield_hold) {
    uint16_t index = 0u;
    if (ram8(g, WRAM_SCENE_VARS + 3u) == 8u) {
        set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y) - 0x0020u);
        set_obj8(g, OBJ_SUB_STATE, 4u);
        g->a = (high_byte(obj16(g, OBJ_Y)) << 8) | 0x11u;
        set_anim(g);
        index = g->y;
    } else {
        uint16_t x_speed = obj16(g, OBJ_X_SPEED);
        set_obj16(g, OBJ_Y, near16(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y) + rom16(g, DOPPLER_SHIELD_HOLD_DATA + x_speed));
        set_obj8(g, OBJ_X_SPEED, (obj8(g, OBJ_X_SPEED) + 2u) & 6u);
        index = x_speed;
    }
    g->y = (uint8_t)index;
}

ROUTINE(doppler_shield_vanish) {
    if ((obj8(g, OBJ_FRAME_FLAGS) & 0x80u) != 0u) {
        set_obj8(g, OBJ_STATE, 4u);
    }
}

ROUTINE(doppler_charge_glow_run) {
    uint16_t second = g->y;
    if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STATE) != 4u) {
        if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) != 8u) {
            uint16_t index = 0u;
            if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) == 0x0Au) {
                if (obj8(g, OBJ_STEP) == 0u) {
                    add_obj8(g, OBJ_STEP, 1);
                    start_anim(g, 8u);
                    return;
                }
                index = (uint8_t)g->y;
            } else {
                if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) == 0x0Cu) {
                    set_obj8(g, OBJ_Y, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y) + 0x12u);
                    if ((obj8(g, OBJ_ATTR) & 0x40u) == 0u) {
                        set_obj8(g, OBJ_X, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_X) + 0x10u);
                    } else {
                        set_obj8(g, OBJ_X, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_X) - 0x10u);
                    }
                    draw_on_screen(g);
                    g->y = (uint8_t)second;
                    step_anim(g);
                    return;
                }
                if (near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_STEP) == 0x0Eu) {
                    set_obj8(g, OBJ_STATE, 4u);
                    g->y = (uint8_t)g->y;
                    return;
                }
                index = second;
            }
            g->y = (uint8_t)index;
            return;
        }
        set_obj8(g, OBJ_Y, near8(g, obj16(g, OBJ_Y_ACCEL) + OBJ_Y) + 0x20u);
        draw_on_screen(g);
        g->y = (uint8_t)second;
        step_anim(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = (uint8_t)g->y;
}

ROUTINE(doppler_effect_remove) {
    remove_object(g);
}
