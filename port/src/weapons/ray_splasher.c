#include "weapons/common.h"

ROUTINE(update_ray_splasher) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0x00u: ray_splasher_start(g); break;
    case 0x02u: ray_splasher_fire(g); break;
    case 0x04u:
    case 0x06u: ray_splasher_end(g); break;
    case 0x08u: ray_splasher_end(g); break;
    case 0x0Au: ray_splasher_remove(g); break;
    default: break;
    }
}

ROUTINE(ray_splasher_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_HEALTH, 0xFFu);
    set_obj8(g, OBJ_TILE_BASE, 0u);
    set_obj8(g, OBJ_LAYER, 0u);
    add_obj8(g, OBJ_INVULNERABLE, 1);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, 1);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x70u) | 6u);
    set_obj8(g, 0x3Du, 0u);
    set_obj8(g, 0x37u, 0u);
    set_obj16(g, OBJ_TILE_SET, (uint16_t)RAY_SPLASHER_START_DATA);
    play_sound_centred(g, 0x43u);
    set_obj8(g, OBJ_SPRITE_SET, 0x0Du);
    g->a = (high_byte((uint16_t)RAY_SPLASHER_START_DATA) << 8) | 0x0Au;
    set_anim(g);
    ray_splasher_fire(g);
}

ROUTINE(ray_splasher_fire) {
    set_obj8(g, OBJ_ATTR, obj8(g, OBJ_ATTR) & 0xBFu);
    set_obj8(g, OBJ_ATTR, (ram8(g, WRAM_PLAYER_ATTR) & 0x40u) | obj8(g, OBJ_ATTR));
    face_and_place_shot_at_muzzle(g);
    if (!g->c) {
        add_obj8(g, 0x37u, 1);
        if (obj8(g, 0x37u) < 0x3Cu) {
            if ((obj8(g, 0x37u) & 7u) == 0u) {
                ray_splasher_spawn_ray(g);
            }
            step_anim(g);
            draw_on_screen(g);
            return;
        }
    }
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(ray_splasher_end) {
    set_obj8(g, OBJ_STATE, 0x0Au);
}

ROUTINE(ray_splasher_remove) {
    add_ram8(g, WRAM_PLAYER_SHOT_COUNT, -1);
    add_ram8(g, WRAM_SHOTS_AFTER_ENEMIES, -1);
    remove_enemy(g);
}

ROUTINE(ray_splasher_spawn_ray) {
    find_shot_slot(g);
    if (g->z) {
        set_near8(g, g->x + OBJ_TYPE, 0x1Cu);
        set_near8(g, g->x, near8(g, g->x) + 1u);
        set_near8(g, g->x + OBJ_STATE, 0u);
        set_near8(g, g->x + OBJ_ATTR, obj8(g, OBJ_ATTR));
        set_near8(g, g->x + OBJ_PARAM, obj8(g, 0x3Du));
        set_obj8(g, 0x3Du, (obj8(g, 0x3Du) + 1u) & 7u);
        set_near16(g, g->x + OBJ_X, obj16(g, OBJ_X));
        set_near16(g, g->x + OBJ_Y, obj16(g, OBJ_Y));
    }
}
