#include "helpers.h"

ROUTINE(update_title_three) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: title_three_start(g); break;
    case 2u: title_three_run(g); break;
    case 4u: title_three_draw(g); break;
    default: break;
    }
}

ROUTINE(title_three_start) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCD20u, 0x000000u + 0x04E0u, 0x0020u);
    g->db = 0x7Fu;
    g->db = own_bank;
    set_obj8(g, OBJ_SPRITE_SET, 3u);
    set_obj8(g, OBJ_TILE_BASE, 0x40u);
    set_obj8(g, OBJ_ATTR, 0x3Fu);
    set_obj8(g, OBJ_LAYER, 6u);
    set_obj8(g, 0x34u, 0u);
    if (obj8(g, OBJ_PARAM) != 0u) {
        set_obj8(g, OBJ_ATTR, 0x0Fu);
        set_obj16(g, OBJ_X_SPEED, 0xFA00u);
        set_obj16(g, OBJ_X, 0x0140u);
        set_obj16(g, OBJ_Y, 0x0086u);
        set_obj8(g, OBJ_STATE, 2u);
        g->y = 0x0040u;
        return;
    }
    set_obj8(g, OBJ_Y, 0x46u);
    set_obj8(g, OBJ_Y + 1u, 0u);
    set_obj8(g, OBJ_X, 0xDEu);
    set_obj8(g, OBJ_X + 1u, 0u);
    g->a = 0xFF00u;
    set_anim(g);
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(title_three_run) {
    switch (obj8(g, OBJ_STEP)) {
    case 0u: title_three_fly_in(g); break;
    case 2u: title_three_turn_back(g); break;
    case 4u: title_three_slide_in(g); break;
    case 6u: title_three_flash(g); break;
    case 8u: title_three_scroll_logo(g); break;
    default: break;
    }
}

ROUTINE(title_three_fly_in) {
    move_object_x(g);
    if (obj16(g, OBJ_X) < 0x0058u) {
        set_obj8(g, OBJ_STEP, 2u);
    }
    title_three_draw(g);
}

ROUTINE(title_three_turn_back) {
    move_object_x(g);
    set_obj16(g, OBJ_X_SPEED, obj16(g, OBJ_X_SPEED) + 0x0100u);
    if (obj16(g, OBJ_X_SPEED) == 0u) {
        set_obj8(g, OBJ_ATTR, 0x3Fu);
    } else if (obj16(g, OBJ_X_SPEED) == 0x0600u) {
        set_obj8(g, OBJ_STEP, 4u);
        title_three_draw(g);
        return;
    }
    title_three_draw(g);
}

ROUTINE(title_three_slide_in) {
    uint16_t second = g->y;
    move_object_x(g);
    if (obj16(g, OBJ_X) < 0x009Au) {
        title_three_draw(g);
        return;
    }
    set_obj8(g, 0x34u, 0u);
    set_obj8(g, OBJ_STEP, 6u);
    uint8_t index = 0x1Eu;
    do {
        set_ram16(g, 0x1CB20u + index, 0x7FFFu);
        index = index - 2u;
    } while ((index & 0x80u) == 0u);
    play_sound_centred(g, 0x41u);
    g->y = second;
    title_three_draw(g);
}

ROUTINE(title_three_flash) {
    if (obj8(g, 0x34u) == 0u) {
        title_three_step_palette(g);
        if (g->c) {
            title_three_draw(g);
            return;
        }
        title_three_target_own_palette(g);
        add_obj8(g, 0x34u, 1);
        title_three_draw(g);
        return;
    }
    if ((uint8_t)(obj8(g, 0x34u) - 1u) != 0u) {
        set_obj8(g, OBJ_STEP, 8u);
        title_three_draw(g);
        return;
    }
    title_three_step_palette(g);
    if (g->c) {
        title_three_draw(g);
        return;
    }
    add_obj8(g, 0x34u, 1);
    title_three_draw(g);
}

ROUTINE(title_three_scroll_logo) {
    if (ram16(g, WRAM_BG2_X) == 0u) {
        set_obj8(g, 0x3Du, 1u);
        title_three_draw(g);
        return;
    }
    add_ram16(g, WRAM_BG2_X, -1);
    add_ram16(g, WRAM_BG2_X, -1);
    add_ram16(g, WRAM_BG2_Y, 1);
    add_ram16(g, WRAM_BG2_Y, 1);
    add_obj16(g, OBJ_X, 1);
    add_obj16(g, OBJ_X, 1);
    add_obj16(g, OBJ_Y, -1);
    add_obj16(g, OBJ_Y, -1);
    title_three_draw(g);
}

ROUTINE(title_three_draw) {
    draw_on_screen(g);
}

ROUTINE(title_three_step_palette) {
    set_ram16(g, 8u, 0x0010u);
    g->x = 0x01E0u;
    step_palette_to_target(g);
    g->y = (uint8_t)g->y;
}

ROUTINE(title_three_target_own_palette) {
    uint8_t own_bank = g->db;
    copy_bytes(g, 0x7F0000u + 0xCB20u, 0x7F0000u + 0xCD20u, 0x0020u);
    g->db = 0x7Fu;
    g->db = own_bank;
    g->y = 0xCB40u;
}
