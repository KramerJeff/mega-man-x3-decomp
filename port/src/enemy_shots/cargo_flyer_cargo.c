#include "helpers.h"

ROUTINE(update_cargo_flyer_cargo) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: cargo_flyer_cargo_start(g); break;
    case 2u: cargo_flyer_cargo_run(g); break;
    case 4u: cargo_flyer_cargo_remove(g); break;
    case 6u: cargo_flyer_cargo_caught(g); break;
    case 8u: cargo_flyer_cargo_resume(g); break;
    case 0x0Au: cargo_flyer_cargo_stunned(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_cargo_start) {
    add_obj8(g, OBJ_STATE, 1);
    add_obj8(g, OBJ_STATE, 1);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    set_obj8(g, OBJ_TILE_BASE, ram8(g, 0x1822Bu));
    set_obj8(g, OBJ_ATTR, ram8(g, 0x1832Bu) | 0x30u);
    set_obj8(g, OBJ_GROUP, obj8(g, OBJ_ATTR));
    set_obj8(g, OBJ_FLOOR_SNAP_OFF, obj8(g, OBJ_ATTR));
    set_obj8(g, 0x37u, obj8(g, OBJ_WEAKNESS));
    set_obj8(g, OBJ_WEAKNESS, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x2Cu);
    start_anim(g, 2u);
    set_obj8(g, OBJ_HITBOX, 0x53u);
    set_obj8(g, OBJ_HITBOX + 1u, 0xD2u);
    set_obj8(g, OBJ_X_ACCEL, near8(g, obj16(g, OBJ_X_SPEED) + OBJ_X_ACCEL));
    set_ram8(g, WRAM_SCENE_VARS + 1u, ram8(g, WRAM_SCENE_VARS + 1u) | obj8(g, OBJ_X_ACCEL));
}

ROUTINE(cargo_flyer_cargo_caught) {
    if (obj8(g, OBJ_SUB_STATE) == 0u) {
        cargo_flyer_cargo_resume(g);
        return;
    }
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            cargo_flyer_cargo_run(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(cargo_flyer_cargo_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_INVULNERABLE, 0u);
    cargo_flyer_cargo_run(g);
}

ROUTINE(cargo_flyer_cargo_stunned) {
    run_enemy_stun(g);
}

ROUTINE(cargo_flyer_cargo_run) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_GROUP));
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: cargo_flyer_cargo_carried(g); break;
    case 2u: cargo_flyer_cargo_released(g); break;
    default: break;
    }
}

ROUTINE(cargo_flyer_cargo_carried) {
    if ((near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) & 0x20u) == 0u) {
        if ((near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) & 0xC0u) != 0u) {
            set_obj8(g, OBJ_SUB_STATE, 0u);
        } else {
            if ((near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) & 1u) == 0u) {
                cargo_flyer_cargo_released(g);
                return;
            }
            add_obj8(g, OBJ_SUB_STATE, 1);
        }
        set_obj8(g, OBJ_STATE, 4u);
        return;
    }
    add_obj8(g, OBJ_SUB_STATE, 1);
    add_obj8(g, OBJ_SUB_STATE, 1);
    cargo_flyer_cargo_released(g);
}

ROUTINE(cargo_flyer_cargo_released) {
    hurt_player_on_touch(g);
    take_shot_hits(g);
    if (!g->z) {
        if (g->v || g->n) {
            if (obj8(g, OBJ_STATE) == 0u) {
                set_near8(g, obj16(g, OBJ_X_SPEED) + 0x35u, near8(g, obj16(g, OBJ_X_SPEED) + 0x35u) | 8u);
            }
            set_obj8(g, OBJ_SUB_STATE, 0u);
            set_obj8(g, OBJ_STATE, 4u);
            return;
        }
        set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xF1u);
    }
    draw_on_screen(g);
}

ROUTINE(cargo_flyer_cargo_remove) {
    if (obj8(g, OBJ_SUB_STATE) != 0u) {
        set_ram8(g, WRAM_SCENE_VARS + 1u, ram8(g, WRAM_SCENE_VARS + 1u) & (obj8(g, OBJ_X_ACCEL) ^ 0xFFu));
        remove_enemy(g);
        return;
    }
    set_a8(g, 0u);
    drop_random_item(g);
    spawn_explosion(g);
    play_sound_here(g, 0x23u);
    set_ram8(g, 0u, obj8(g, OBJ_LAYER));
    set_ram8(g, 1u, 0u);
    set_a8(g, 3u);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    set_a8(g, (uint8_t)g->a + 1u);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    spawn_debris_piece(g);
    add_obj8(g, OBJ_SUB_STATE, 1);
}
