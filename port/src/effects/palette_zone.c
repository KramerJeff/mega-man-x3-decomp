#include "effects/common.h"

ROUTINE(palette_zone_remove) {
    remove_and_respawn(g);
}

ROUTINE(update_palette_zone) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: palette_zone_start(g); break;
    case 2u: palette_zone_wait(g); break;
    case 4u: palette_zone_run(g); break;
    default: break;
    }
}

ROUTINE(palette_zone_start) {
    uint16_t index = 0u;
    if (ram8(g, WRAM_STAGE) == 2u) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + 4u) & 0x40u) != 0u) {
            if (obj8(g, OBJ_PARAM) >= 0x11u) {
                index = 0x1818u;
                do {
                    if (near16(g, index) != 0u) {
                        set_ram16(g, 0u, g->dp);
                        if (index != ram16(g, 0u) && near16(g, index + OBJ_TYPE) == obj16(g, OBJ_TYPE)) {
                            g->y = (uint8_t)g->y;
                            remove_and_respawn(g);
                            return;
                        }
                    }
                    index = index + 0x0020u;
                } while (index < 0x1D18u);
                set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
                set_obj8(g, OBJ_STATE, 2u);
                g->y = (uint8_t)g->y;
                return;
            }
        } else if (obj8(g, OBJ_PARAM) < 0x11u || (obj8(g, OBJ_PARAM) < 0x58u && obj8(g, OBJ_PARAM) >= 0x20u)) {
            index = 0x1818u;
            do {
                if (near16(g, index) != 0u) {
                    set_ram16(g, 0u, g->dp);
                    if (index != ram16(g, 0u) && near16(g, index + OBJ_TYPE) == obj16(g, OBJ_TYPE)) {
                        g->y = (uint8_t)g->y;
                        remove_and_respawn(g);
                        return;
                    }
                }
                index = index + 0x0020u;
            } while (index < 0x1D18u);
            set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
            set_obj8(g, OBJ_STATE, 2u);
            g->y = (uint8_t)g->y;
            return;
        }
        g->y = (uint8_t)g->y;
        remove_for_good(g);
        return;
    }
    index = 0x1818u;
    do {
        if (near16(g, index) != 0u) {
            set_ram16(g, 0u, g->dp);
            if (index != ram16(g, 0u) && near16(g, index + OBJ_TYPE) == obj16(g, OBJ_TYPE)) {
                g->y = (uint8_t)g->y;
                remove_and_respawn(g);
                return;
            }
        }
        index = index + 0x0020u;
    } while (index < 0x1D18u);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) | 0x80u);
    set_obj8(g, OBJ_STATE, 2u);
    g->y = (uint8_t)g->y;
}

ROUTINE(palette_zone_wait) {
    check_palette_zone(g);
    if (!g->c) {
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->db = 5u;
    set_obj16(g, OBJ_ANIM_STEP, rom16(g, MOVE_PARTS_DATA + (uint16_t)(obj8(g, OBJ_PARAM) << 1)));
    set_obj8(g, OBJ_FRAME_FLAGS, mem8(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP)));
    add_obj16(g, OBJ_ANIM_STEP, 1);
    set_obj8(g, OBJ_TILE_BASE, mem8(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP)));
    add_obj16(g, OBJ_ANIM_STEP, 1);
    set_obj8(g, OBJ_ANIM_TIMER, mem8(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP)));
    set_ram16(g, 0x10u, mem16(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP) + 1u));
    set_ram16(g, 0x12u, 0x000Cu);
    set_ram16(g, 2u, obj8(g, OBJ_TILE_BASE));
    uint16_t own_page = g->dp;
    uint8_t frame_flags = obj8(g, OBJ_FRAME_FLAGS);
    g->dp = 0u;
    uint8_t index = frame_flags;
    uint8_t index_2 = 0u;
    do {
        set_ram16(g, WRAM_PALETTE + index, mem16(g, ram24(g, 0x10u) + index_2));
        add_ram16(g, 2u, -1);
        index = index + 2u;
        index_2 = index_2 + 2u;
    } while (ram16(g, 2u) != 0u);
    g->dp = own_page;
    add_ram8(g, WRAM_PALETTE_DIRTY, 1);
    g->db = 6u;
    g->y = index_2;
}

ROUTINE(palette_zone_run) {
    uint16_t second = g->y;
    check_palette_zone(g);
    if (!g->c) {
        return;
    }
    if (ram8(g, WRAM_FREEZE_PALETTE_SCRIPTS) == 0u) {
        add_obj8(g, OBJ_ANIM_TIMER, -1);
        if (obj8(g, OBJ_ANIM_TIMER) == 0u) {
            g->db = 5u;
            add_obj16(g, OBJ_ANIM_STEP, 3);
            if (mem8(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP)) == 0u) {
                add_obj16(g, OBJ_ANIM_STEP, 1);
                set_obj16(g, OBJ_ANIM_STEP, obj16(g, OBJ_ANIM_STEP) + mem16(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP)));
            }
            set_obj8(g, OBJ_ANIM_TIMER, mem8(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP)));
            set_ram16(g, 0x10u, mem16(g, 0x050000u + (uint32_t)obj16(g, OBJ_ANIM_STEP) + 1u));
            set_ram16(g, 0x12u, 0x000Cu);
            set_ram16(g, 2u, obj8(g, OBJ_TILE_BASE));
            uint16_t own_page = g->dp;
            uint8_t frame_flags = obj8(g, OBJ_FRAME_FLAGS);
            g->dp = 0u;
            uint8_t index = frame_flags;
            uint8_t index_2 = 0u;
            do {
                set_ram16(g, WRAM_PALETTE + index, mem16(g, ram24(g, 0x10u) + index_2));
                add_ram16(g, 2u, -1);
                index = index + 2u;
                index_2 = index_2 + 2u;
            } while (ram16(g, 2u) != 0u);
            g->dp = own_page;
            add_ram8(g, WRAM_PALETTE_DIRTY, 1);
            g->db = 6u;
            g->y = index_2;
            return;
        }
    }
    g->y = (uint8_t)second;
}

ROUTINE(check_palette_zone) {
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u && (ram8(g, WRAM_MESSAGE_FLAGS + 1u) & 0x80u) == 0u && ram16(g, WRAM_PLAYER_X) >= rom16(g, CHECK_PALETTE_ZONE_DATA + (uint16_t)(obj8(g, OBJ_PARAM) << 3)) && ram16(g, WRAM_PLAYER_X) < rom16(g, CHECK_PALETTE_ZONE_DATA_2 + (uint16_t)(obj8(g, OBJ_PARAM) << 3)) && ram16(g, WRAM_PLAYER_Y) >= rom16(g, CHECK_PALETTE_ZONE_DATA_3 + (uint16_t)(obj8(g, OBJ_PARAM) << 3)) && ram16(g, WRAM_PLAYER_Y) < rom16(g, CHECK_PALETTE_ZONE_DATA_4 + (uint16_t)(obj8(g, OBJ_PARAM) << 3))) {
        g->y = (uint8_t)g->y;
        g->c = true;
        return;
    }
    g->y = (uint8_t)g->y;
    g->c = false;
}
