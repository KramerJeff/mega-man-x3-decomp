#include "helpers.h"

ROUTINE(update_charge_glow) {
    uint8_t index = 0u;
    if (obj8(g, OBJ_STATE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_STATE, 1);
        set_obj8(g, OBJ_TILE_BASE, 0u);
        set_obj8(g, OBJ_LAYER, 2u);
        set_obj8(g, 0x33u, ram8(g, WRAM_PLAYER_WEAPON));
        set_obj8(g, OBJ_SPRITE_SET, 0x6Fu);
        set_obj8(g, OBJ_ATTR, 0u);
        set_obj8(g, OBJ_GROUP, 0u);
        start_anim(g, 0u);
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_Y_ACCEL, ram8(g, WRAM_PLAYER_CHARGE_TIME));
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u && ram8(g, WRAM_PLAYER_WEAPON) != 0x12u) {
        if (ram8(g, WRAM_PLAYER_WEAPON) != obj8(g, OBJ_X_ACCEL) && (ram8(g, WRAM_PLAYER_WEAPON) | obj8(g, OBJ_ACTIVE)) != 0u) {
            if (obj8(g, OBJ_Y_ACCEL) >= 0x8Cu) {
                set_obj8(g, OBJ_Y_ACCEL, 0x8Cu);
            }
        } else {
            add_obj8(g, OBJ_Y_ACCEL, -1);
        }
        if (ram8(g, WRAM_PLAYER_CHARGE_STATE) != 0x0Cu && ram8(g, WRAM_PLAYER_CHARGE_STATE) >= 4u) {
            if (obj8(g, OBJ_Y_ACCEL) == 0x50u) {
                set_obj8(g, OBJ_SPRITE_SET, 0x70u);
                set_obj8(g, OBJ_GROUP, 4u);
            } else if (ram8(g, WRAM_PLAYER_CHARACTER) != 0u || (ram8(g, WRAM_ARMOUR) & 2u) != 0u) {
                if (obj8(g, OBJ_Y_ACCEL) != 0x8Cu) {
                    if (obj8(g, OBJ_Y_ACCEL) == 0xC8u && ram8(g, WRAM_PLAYER_SABRE_READY) != 0u) {
                        set_obj8(g, OBJ_GROUP, 0u);
                    }
                } else {
                    set_obj8(g, OBJ_SPRITE_SET, 0x71u);
                    set_obj8(g, OBJ_GROUP, 4u);
                }
            }
            set_obj16(g, OBJ_X, ram16(g, WRAM_PLAYER_X));
            set_obj16(g, OBJ_Y, ram16(g, WRAM_PLAYER_Y));
            set_obj8(g, OBJ_X_ACCEL, ram8(g, WRAM_PLAYER_WEAPON));
            set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | obj8(g, OBJ_GROUP));
            g->y = index;
            step_anim(g);
            draw_on_screen(g);
            return;
        }
    }
    set_ram8(g, WRAM_PLAYER_SCENE_FLAGS, ram8(g, WRAM_PLAYER_SCENE_FLAGS) & 0xFEu);
    g->y = index;
    remove_object(g);
}
