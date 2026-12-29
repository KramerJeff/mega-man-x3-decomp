#include "title/common.h"

#define JOYPAD_ONLY 0x01u
#define NMI_AND_IRQ 0x31u
#define CX4_LOCK_REGISTER 0x7F4Cu
#define IRQ_COUNTER 0x1FDEu
#define IRQ_VECTOR 0x1FF8u
#define SPLIT_SCREEN_IN_RAM 0x24AEu
#define ZOOM_SPEED 0x1F100u
#define LOGO_COLOUR 0x2BEAu
#define TITLE_OBJECT 0x0D18u
#define TITLE_OBJECT_TYPE 0x0D22u
#define TITLE_OBJECT_PARAM 0x0D23u
#define TITLE_OBJECT_DONE 0x0D55u
#define TITLE_FLASH_TASK_SLOT (WRAM_TASKS + 0x10u)
#define VRAM_MODE_REGISTER 0x2115u
#define VRAM_ADDRESS 0x2116u
#define VRAM_DATA 0x2118u
#define WRAM_PORT_LOW 0x2181u
#define WRAM_PORT_MIDDLE 0x2182u
#define WRAM_PORT_HIGH 0x2183u
#define DMA1_MODE 0x4310u
#define DMA1_TARGET 0x4311u
#define DMA1_SOURCE_LOW 0x4312u
#define DMA1_SOURCE_HIGH 0x4313u
#define DMA1_SOURCE_BANK 0x4314u
#define DMA1_SIZE_LOW 0x4315u
#define DMA1_SIZE_HIGH 0x4316u
#define DMA_START 0x420Bu
#define CX4_POINT_X 0x6001u
#define CX4_POINT_Y 0x6005u
#define CX4_POINT_Z 0x6009u
#define CX4_LINE_LIST 0x6600u
#define CX4_EXTRA_POINTS 0x6AFEu
#define CX4_VIEW 0x7F80u
#define WIREFRAME_ZOOM 0x0A5Bu
#define WIREFRAME_END_TIMER 0x0A5Du
#define TILE_MASKS 0x0AF00u
#define TILE_BITS 0x0AF08u
#define TILE_PLANE 0x0B000u
#define COUNT 0x00u
#define COUNT_HIGH 0x01u
#define ROW_LOW 0x02u
#define TILE_COLUMN 0x06u
#define TILE_ROW 0x07u
#define EDGES 0x0Cu
#define EDGES_HIGH 0x0Du
#define PIXELS 0x0Eu
#define POINT_X_SUB 0x10u
#define POINT_X 0x11u
#define POINT_X_WORD 0x12u
#define POINT_Y_SUB 0x14u
#define POINT_Y 0x15u
#define POINT_Y_WORD 0x16u
#define STEP_X 0x19u
#define STEP_Y 0x1Du
#define TILE_CACHE 0x20u
#define TILE_AT 0x2Cu

static void start_interrupts(Game *g) {
    reg_write8(g, NMITIMEN, NMI_AND_IRQ);
}

static void spin_wireframe(Game *g) {
    clear_wireframe_picture(g);
    wireframe_logo_load_points(g);
    wireframe_logo_set_view(g);
    start_interrupts(g);
    set_a8(g, 5u);
    g->y = 0u;
    cx4_run_no_guard(g);
    draw_wireframe_lines(g);
    set_ram8(g, WRAM_SURFACE_UPLOAD, (uint8_t)(ram8(g, WRAM_SURFACE_UPLOAD) + 1u));
    wireframe_logo_move(g);
    copy_logo_scroll_long(g);
    do {
        check_intro_skip(g);
    } while (ram8(g, WRAM_SURFACE_UPLOAD) != 0u);
}

static void start_split_screen(Game *g) {
    unsigned i;
    reg_write8(g, NMITIMEN, JOYPAD_ONLY);
    set_ram8(g, IRQ_COUNTER, 0u);
    set_ram8(g, WRAM_PLAYER_COMBO_TIMER, rom8(g, RUN_WIREFRAME_LOGO_PLAYER_COMBO_TIMER));
    set_ram8(g, WRAM_PLAYER_WALL_KICK_KIND, rom8(g, RUN_WIREFRAME_LOGO_PLAYER_WALL_KICK_KIND));
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP, rom8(g, RUN_WIREFRAME_LOGO_PLAYER_CHARGE_FLASH_STEP));
    set_ram8(g, WRAM_PLAYER_PAUSE_TIMER, 0u);
    set_ram8(g, WIREFRAME_ZOOM, 0u);
    set_ram8(g, ZOOM_SPEED, 0x11u);
    set_ram8(g, ZOOM_SPEED + 1u, 0x06u);
    set_ram8(g, ZOOM_SPEED + 2u, 0u);
    set_ram16(g, IRQ_VECTOR, SPLIT_SCREEN_IN_RAM);
    reg_write8(g, HTIMEL, 0xFFu);
    reg_write8(g, HTIMEH, 0u);
    reg_write8(g, VTIMEL, 0x20u);
    reg_write8(g, VTIMEH, 0u);
    set_ram8(g, WRAM_IRQ_HALF_COUNTER, 0u);
    start_interrupts(g);
    reg_write8(g, BGMODE, 0x01u);
    reg_write8(g, CGADSUB, 0u);
    set_ram8(g, WRAM_COLOUR_MATH, 0u);
    set_ram8(g, WRAM_BG34_TILES, 0x06u);
    set_ram8(g, WRAM_BG3_MAP, 0x78u);
    set_ram8(g, WRAM_BG_MODE, 0x09u);
    set_ram8(g, WRAM_SURFACE_UPLOAD, (uint8_t)(ram8(g, WRAM_SURFACE_UPLOAD) + 1u));
    reset_logo_scroll_long(g);
    set_ram16(g, WRAM_PLAYER_ATTR, rom16(g, RUN_WIREFRAME_LOGO_PLAYER_ATTR));
    set_ram16(g, WRAM_PLAYER_ANIM_STEP + 1u, rom16(g, RUN_WIREFRAME_LOGO_PLAYER_ANIM_STEP));
    set_ram16(g, WRAM_PALETTE, 0u);
    set_ram16(g, WRAM_PALETTE + 2u, LOGO_COLOUR);
    set_ram16(g, WRAM_PALETTE + 4u, LOGO_COLOUR);
    set_ram16(g, WRAM_PALETTE + 6u, LOGO_COLOUR);
    set_ram8(g, WRAM_PALETTE_DIRTY, (uint8_t)(ram8(g, WRAM_PALETTE_DIRTY) + 1u));
    for (i = 0u; i < 0x10u; i++) {
        set_ram8(g, TILE_MASKS + i, rom8(g, RUN_WIREFRAME_LOGO_DATA + i));
    }
    reg_write8(g, CX4_LOCK_REGISTER, 0u);
    start_interrupts(g);
    set_a8(g, 5u);
    g->x = 0u;
    cx4_load_page_no_guard(g);
}

ROUTINE(run_wireframe_logo) {
    g->a = 0u;
    g->dp = 0u;
    start_split_screen(g);
    check_intro_skip(g);
    set_ram8(g, WRAM_MAIN_LAYERS, 0x05u);
    set_ram8(g, WRAM_SUB_LAYERS, 0x05u);
    set_ram8(g, WRAM_PLAYER_LADDER_OFFSET, 1u);
    do {
        spin_wireframe(g);
    } while (ram8(g, WRAM_PLAYER_LADDER_OFFSET) != 0u);
    set_ram16(g, WRAM_BG2_X, 0x0040u);
    set_ram16(g, WRAM_BG2_Y, 0xFFC0u);
    do {
        check_intro_skip(g);
    } while (ram8(g, TITLE_FLASH_TASK_SLOT) != 0u);
    clear_objects_long(g);
    set_ram8(g, TITLE_OBJECT, 1u);
    set_ram8(g, TITLE_OBJECT_TYPE, 7u);
    set_ram8(g, TITLE_OBJECT_PARAM, 2u);
    set_ram8(g, TITLE_OBJECT_DONE, 0u);
    load_palettes(g, 0x02u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
    draw_all_sprites_far(g);
    set_ram8(g, WRAM_BAR_X, 0u);
    set_ram8(g, WRAM_BAR_SPRITE_COUNT, 0u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 8u);
    do {
        check_intro_skip(g);
        update_enemies_long(g);
        draw_all_sprites_far(g);
    } while (ram8(g, TITLE_OBJECT_DONE) == 0u);
    set_ram8(g, WRAM_PLAYER_MOVE_FLAGS, 0x7Eu);
    do {
        check_intro_skip(g);
        set_ram8(g, WRAM_PLAYER_MOVE_FLAGS, (uint8_t)(ram8(g, WRAM_PLAYER_MOVE_FLAGS) - 1u));
    } while (ram8(g, WRAM_PLAYER_MOVE_FLAGS) != 0u);
    set_ram8(g, WRAM_GAME_MODE, 0u);
    set_ram8(g, WRAM_GAME_STEP, 4u);
    set_ram8(g, WRAM_GAME_SUB_STEP, 4u);
    set_ram8(g, 0x003Bu, 0u);
    set_ram8(g, 0x003Cu, 0u);
    stop_split_screen_long(g);
}

ROUTINE(wireframe_logo_move) {
    if (ram8(g, WRAM_PLAYER_LADDER_OFFSET) != 0u) {
        switch ((uint8_t)(ram8(g, WRAM_PLAYER_PAUSE_TIMER) << 1)) {
        case 0u: wireframe_logo_slide_in(g); break;
        case 2u: wireframe_logo_slide_up(g); break;
        case 4u: wireframe_logo_straighten(g); break;
        case 6u: wireframe_logo_end(g); break;
        default: break;
        }
        return;
    }
    add_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP, 8);
    wireframe_logo_grow(g);
}

ROUTINE(wireframe_logo_slide_in) {
    add_ram16(g, WRAM_PLAYER_ANIM_STEP + 1u, -1);
    add_ram16(g, WRAM_PLAYER_ANIM_STEP + 1u, -1);
    if (ram16(g, WRAM_PLAYER_ANIM_STEP + 1u) == 0xFFF0u) {
        add_ram8(g, WRAM_PLAYER_PAUSE_TIMER, 1);
    }
    add_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP, 8);
    wireframe_logo_grow(g);
}

ROUTINE(wireframe_logo_slide_up) {
    wireframe_logo_grow(g);
    wireframe_logo_grow(g);
    add_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP, 8);
    add_ram16(g, WRAM_PLAYER_ANIM_STEP + 1u, -1);
    add_ram16(g, WRAM_PLAYER_ANIM_STEP + 1u, -1);
    add_ram16(g, WRAM_PLAYER_ANIM_STEP + 1u, -1);
    if (ram16(g, WRAM_PLAYER_ANIM_STEP + 1u) == 0xFFB1u) {
        add_ram8(g, WRAM_PLAYER_PAUSE_TIMER, 1);
    }
}

ROUTINE(wireframe_logo_straighten) {
    wireframe_logo_grow(g);
    wireframe_logo_grow(g);
    if ((ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP) & 0x7Fu) != 0u) {
        add_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP, 8);
        return;
    }
    if (ram8(g, WRAM_PLAYER_COMBO_TIMER) != 4u) {
        add_ram8(g, WRAM_PLAYER_COMBO_TIMER, -4);
        return;
    }
    set_ram8(g, WRAM_PLAYER_PAUSE_TIMER + 1u, 8u);
    add_ram8(g, WRAM_PLAYER_PAUSE_TIMER, 1);
}

ROUTINE(wireframe_logo_end) {
    add_ram8(g, WRAM_PLAYER_PAUSE_TIMER + 1u, -1);
    if (ram8(g, WRAM_PLAYER_PAUSE_TIMER + 1u) == 0u) {
        set_ram8(g, WRAM_SURFACE_UPLOAD, 0u);
        stop_split_screen_long(g);
        nmi_on(g);
        g->a = 0x9668u;
        g->x = 0x0010u;
        task_start_long(g);
        set_ram8(g, WRAM_PLAYER_LADDER_OFFSET, 0u);
    }
}

ROUTINE(wireframe_logo_old_spin) {
    add_ram8(g, WRAM_PLAYER_COMBO_TIMER, 2);
    add_ram8(g, WRAM_PLAYER_WALL_KICK_KIND, 6);
    add_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP, 1);
    set_a8(g, ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP));
}

ROUTINE(wireframe_logo_old_grow) {
    wireframe_logo_grow(g);
}

ROUTINE(wireframe_logo_old_finish_spin) {
    wireframe_logo_old_spin(g);
    set_a8(g, (uint8_t)(ram8(g, WRAM_PLAYER_COMBO_TIMER) | ram8(g, WRAM_PLAYER_WALL_KICK_KIND) | ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP)));
    if ((uint8_t)g->a == 0u) {
        set_a8(g, 8u);
        set_ram8(g, WIREFRAME_END_TIMER, 8u);
        set_ram8(g, WRAM_PLAYER_PAUSE_TIMER, (uint8_t)(ram8(g, WRAM_PLAYER_PAUSE_TIMER) + 1u));
    }
}

ROUTINE(wireframe_logo_old_end) {
    add_ram8(g, WRAM_PLAYER_PAUSE_TIMER + 1u, -1);
    if (ram8(g, WRAM_PLAYER_PAUSE_TIMER + 1u) == 0u) {
        set_ram8(g, WRAM_SURFACE_UPLOAD, 0u);
        stop_split_screen_long(g);
        nmi_on(g);
        g->a = 0x9668u;
        g->x = 0x0010u;
        task_start_long(g);
        set_ram8(g, WRAM_PLAYER_LADDER_OFFSET, 0u);
    }
}

ROUTINE(wireframe_logo_grow) {
    uint8_t value = 0u;
    if ((uint8_t)(ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP + 1u) + 2u) < 0x90u) {
        value = ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP + 1u) + 2u;
    } else {
        value = 0x90u;
    }
    set_ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP + 1u, value);
}

ROUTINE(wireframe_logo_set_view) {
    uint8_t view[15];
    unsigned i;
    view[0] = rom8(g, WIREFRAME_LOGO_SET_VIEW_DATA);
    reg_write8(g, CX4_VIEW, view[0]);
    reg_write8(g, CX4_VIEW + 1u, 0u);
    reg_write8(g, CX4_VIEW + 2u, 0u);
    reg_write8(g, CX4_VIEW + 3u, ram8(g, WRAM_PLAYER_COMBO_TIMER));
    reg_write8(g, CX4_VIEW + 4u, 0u);
    reg_write8(g, CX4_VIEW + 5u, 0u);
    reg_write8(g, CX4_VIEW + 6u, ram8(g, WRAM_PLAYER_WALL_KICK_KIND));
    for (i = 7u; i <= 8u; i++) {
        reg_write8(g, CX4_VIEW + i, 0u);
    }
    reg_write8(g, CX4_VIEW + 9u, ram8(g, WRAM_PLAYER_CHARGE_FLASH_STEP));
    reg_write8(g, CX4_VIEW + 10u, 0x90u);
    reg_write8(g, CX4_VIEW + 11u, 0u);
    reg_write8(g, CX4_VIEW + 12u, ram8(g, WIREFRAME_ZOOM));
    reg_write8(g, CX4_VIEW + 13u, 0u);
    reg_write8(g, CX4_VIEW + 14u, 0u);
    set_a8(g, ram8(g, WIREFRAME_ZOOM));
}

ROUTINE(wireframe_logo_load_points) {
    uint16_t at = 0u;
    uint16_t from = 0u;
    set_obj8(g, COUNT, rom8(g, WIREFRAME_LOGO_SET_VIEW_DATA));
    set_obj8(g, COUNT_HIGH, 0u);
    do {
        reg_write16(g, 0x6000u + at, 0u);
        reg_write16(g, 0x6004u + at, 0u);
        reg_write16(g, 0x6008u + at, 0u);
        reg_write16(g, CX4_POINT_X + at, rom16(g, WIREFRAME_LOGO_LOAD_POINTS_DATA + from));
        reg_write16(g, CX4_POINT_Y + at, rom16(g, WIREFRAME_LOGO_LOAD_POINTS_DATA_2 + from));
        reg_write16(g, CX4_POINT_Z + at, rom16(g, WIREFRAME_LOGO_LOAD_POINTS_DATA_3 + from));
        from = (uint16_t)(from + 6u);
        at = (uint16_t)(at + 0x10u);
        set_obj16(g, COUNT, (uint16_t)(obj16(g, COUNT) - 1u));
    } while (obj16(g, COUNT) != 0u);
    for (at = 0x6Eu; at != 0u; at = (uint16_t)(at - 2u)) {
        g->a = rom16(g, WIREFRAME_LOGO_LOAD_POINTS_DATA_4 + at);
        reg_write16(g, CX4_EXTRA_POINTS + at, g->a);
    }
    g->x = 0u;
    g->y = (uint8_t)from;
}

ROUTINE(set_wireframe_tilemap_long) {
    set_wireframe_tilemap(g);
}

ROUTINE(set_wireframe_tilemap) {
    uint16_t tile = 0x2002u;
    int row;
    int i;
    reg_write8(g, VRAM_MODE_REGISTER, 0x80u);
    reg_write16(g, VRAM_ADDRESS, 0x7800u);
    for (row = 0; row < 0x14; row++) {
        reg_write16(g, VRAM_DATA, 0u);
        reg_write16(g, VRAM_DATA, 0u);
        for (i = 0; i < 0x1C; i++) {
            reg_write16(g, VRAM_DATA, tile);
            tile = (uint16_t)(tile + 1u);
        }
        reg_write16(g, VRAM_DATA, 0u);
        reg_write16(g, VRAM_DATA, 0u);
        tile = (uint16_t)(tile + 4u);
    }
    for (i = 0; i < 0x20 + 11 * 0x100; i++) {
        reg_write16(g, VRAM_DATA, 0u);
    }
    g->a = tile;
    g->x = 0u;
    g->y = 0u;
}

ROUTINE(clear_wireframe_picture_long) {
    clear_wireframe_picture(g);
}

ROUTINE(clear_wireframe_picture) {
    reg_write8(g, WRAM_PORT_LOW, 0u);
    reg_write8(g, WRAM_PORT_MIDDLE, 0xB0u);
    reg_write8(g, WRAM_PORT_HIGH, 0u);
    reg_write8(g, DMA1_MODE, 0x08u);
    reg_write8(g, DMA1_TARGET, 0x80u);
    reg_write8(g, DMA1_SOURCE_LOW, (uint8_t)CLEAR_WIREFRAME_PICTURE_DATA);
    reg_write8(g, DMA1_SOURCE_HIGH, high_byte(CLEAR_WIREFRAME_PICTURE_DATA));
    reg_write8(g, DMA1_SOURCE_BANK, 0x07u);
    reg_write8(g, DMA1_SIZE_LOW, 0u);
    reg_write8(g, DMA1_SIZE_HIGH, 0x28u);
    reg_write8(g, DMA_START, 0x02u);
    set_a8(g, 0x02u);
}

static void store_tile_cache(Game *g, uint16_t at) {
    unsigned line;
    for (line = 0u; line < 8u; line++) {
        set_ram8(g, TILE_PLANE + line * 0x40u + at, obj8(g, TILE_CACHE + line));
    }
}

static bool left_tile(const Game *g) {
    return (obj8(g, POINT_X_WORD) & 0xF8u) != obj8(g, TILE_COLUMN) || (obj8(g, POINT_Y_WORD) & 0xF8u) != obj8(g, TILE_ROW);
}

static void plot_line(Game *g) {
    do {
        uint8_t line;
        uint8_t dot;
        if (left_tile(g)) {
            wireframe_next_tile(g);
        }
        line = obj8(g, POINT_Y_WORD) & 7u;
        dot = obj8(g, POINT_X_WORD) & 7u;
        set_obj8(g, TILE_CACHE + line, (uint8_t)((obj8(g, TILE_CACHE + line) & ram8(g, TILE_MASKS + dot)) | ram8(g, TILE_BITS + dot)));
        set_obj16(g, POINT_X, (uint16_t)(obj16(g, POINT_X) + obj16(g, STEP_X)));
        set_obj16(g, POINT_Y, (uint16_t)(obj16(g, POINT_Y) + obj16(g, STEP_Y)));
        set_obj8(g, PIXELS, (uint8_t)(obj8(g, PIXELS) - 1u));
    } while (obj8(g, PIXELS) != 0u);
}

ROUTINE(draw_wireframe_lines) {
    uint16_t edge = 0u;
    uint16_t line = 0u;
    set_obj8(g, TILE_AT, 0u);
    set_obj8(g, TILE_AT + 1u, 0u);
    set_obj8(g, TILE_COLUMN, 0u);
    set_obj8(g, TILE_ROW, 0u);
    set_obj8(g, EDGES, rom8(g, DRAW_WIREFRAME_LINES_DATA));
    set_obj8(g, EDGES_HIGH, 0u);
    do {
        uint16_t point = (uint16_t)((rom16(g, DRAW_WIREFRAME_LINES_DATA_2 + edge) & 0xFFu) << 4);
        uint16_t x = reg_read16(g, CX4_POINT_X + point);
        uint16_t y;
        set_obj16(g, POINT_X_SUB, 0u);
        set_obj16(g, POINT_X_WORD, x);
        y = reg_read16(g, CX4_POINT_Y + point);
        set_obj16(g, POINT_Y_SUB, 0u);
        set_obj16(g, POINT_Y_WORD, y);
        set_obj16(g, PIXELS, reg_read16(g, CX4_LINE_LIST + line) & 0xFFu);
        set_obj16(g, STEP_X, reg_read16(g, CX4_LINE_LIST + 2u + line));
        set_obj16(g, STEP_Y, reg_read16(g, CX4_LINE_LIST + 5u + line));
        plot_line(g);
        line = (uint16_t)(line + 8u);
        edge = (uint16_t)(edge + 2u);
        set_obj16(g, EDGES, (uint16_t)(obj16(g, EDGES) - 1u));
    } while (obj16(g, EDGES) != 0u);
    {
        uint16_t at = obj16(g, TILE_AT);
        store_tile_cache(g, at);
        g->x = (uint8_t)at;
    }
    g->y = (uint8_t)line;
}

ROUTINE(wireframe_next_tile) {
    uint16_t at;
    uint16_t place;
    unsigned line;
    set_obj8(g, TILE_COLUMN, obj8(g, POINT_X_WORD) & 0xF8u);
    set_obj8(g, TILE_ROW, obj8(g, POINT_Y_WORD) & 0xF8u);
    at = obj16(g, TILE_AT);
    if (at != 0u) {
        store_tile_cache(g, at);
    }
    place = (uint16_t)(obj16(g, TILE_COLUMN) >> 2);
    set_obj16(g, ROW_LOW, place & 0x00FEu);
    place = (uint16_t)((place & 0xFFC0u) + (place & 0x00FEu));
    set_obj16(g, TILE_AT, place);
    for (line = 0u; line < 8u; line++) {
        set_obj8(g, TILE_CACHE + line, ram8(g, TILE_PLANE + line * 0x40u + place));
    }
    g->a = (uint16_t)((place & 0xFF00u) | obj8(g, TILE_CACHE + 7u));
    g->y = (uint8_t)place;
    g->x = (uint8_t)at;
}
