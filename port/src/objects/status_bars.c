#include "helpers.h"

#define CX4 0x060000u
#define HEALTH_SPRITES 0x6000u
#define WEAPON_SPRITES 0x601Cu
#define BOSS_SPRITES 0x6040u
#define HIGH_TABLE 0x6200u
#define BOSS_HEALTH 0x27u
#define BAR_LEFT 0x00u
#define BAR_Y 0x01u
#define BAR_STORED 0x02u
#define FIRST_Y 0x40u
#define HIDDEN_Y 0xE0u
#define SEGMENT 0x10u
#define FULL_TILE 0x80u
#define EMPTY_TILE 0x82u
#define END_TILE 0x84u
#define TILE_PALETTE 0x34u
#define FULL_WEAPON 0x1Cu
#define BOSS_MAX 0x20u
#define REDRAW 0x80u
#define DRAWN 0x40u
#define WEAPON_ENERGY (WRAM_SUB_TANKS + 3u)

typedef struct {
    uint16_t base;
    uint16_t at;
    uint8_t y;
} Bar;

static void sprite_byte(Game *g, uint32_t address, uint8_t value) {
    reg_write8(g, CX4 | address, value);
}

static void add_segment(Game *g, Bar *bar, uint8_t y, uint8_t tile) {
    sprite_byte(g, (uint32_t)bar->base + 1u + bar->at, y);
    bar->y = (uint8_t)(y - SEGMENT);
    set_obj8(g, BAR_Y, bar->y);
    sprite_byte(g, (uint32_t)bar->base + 2u + bar->at, tile);
    bar->at = (uint16_t)(bar->at + 4u);
}

static bool add_whole_or_part(Game *g, Bar *bar, uint8_t *left, uint8_t tile) {
    *left = (uint8_t)(*left - 8u);
    bool part = (*left & 0x80u) != 0u;
    uint8_t rest = part ? (uint8_t)(*left * 2u) : *left;
    set_obj8(g, BAR_LEFT, rest);
    add_segment(g, bar, part ? (uint8_t)(bar->y - rest) : bar->y, tile);
    return part;
}

static void fill_full(Game *g, Bar *bar, uint8_t left) {
    set_obj8(g, BAR_LEFT, left);
    set_obj8(g, BAR_Y, bar->y);
    while (left != 0u) {
        if (add_whole_or_part(g, bar, &left, FULL_TILE)) {
            break;
        }
    }
}

static void fill_empty(Game *g, Bar *bar, uint8_t left) {
    set_obj8(g, BAR_LEFT, left);
    while (!add_whole_or_part(g, bar, &left, EMPTY_TILE)) {
    }
    sprite_byte(g, (uint32_t)bar->base + 1u + bar->at, bar->y);
    sprite_byte(g, (uint32_t)bar->base + 2u + bar->at, END_TILE);
}

static void set_bar_area(Game *g, uint8_t x, uint8_t sprites) {
    set_obj8(g, WRAM_BAR_X, x);
    set_obj8(g, WRAM_BAR_X + 1u, 0u);
    set_obj8(g, WRAM_BAR_SPRITE_COUNT, sprites);
}

static void hide_sprites(Game *g, uint16_t base, uint32_t count) {
    for (int i = (int)count - 1; i >= 0; i--) {
        sprite_byte(g, (uint32_t)base + 1u + (uint32_t)i * 4u, HIDDEN_Y);
    }
}

static void place_sprites(Game *g, uint16_t base, uint32_t count, uint8_t x, uint8_t palette) {
    for (uint32_t i = 0; i < count; i++) {
        uint32_t at = (uint32_t)base + i * 4u;
        sprite_byte(g, at, x);
        sprite_byte(g, at + 1u, HIDDEN_Y);
        sprite_byte(g, at + 2u, FULL_TILE);
        sprite_byte(g, at + 3u, palette);
    }
}

ROUTINE(update_health_bar) {
    switch (ram8(g, WRAM_HEALTH_BAR_STATE)) {
    case 0u: health_bar_start(g); break;
    case 2u: health_bar_show(g); break;
    case 4u: health_bar_hide(g); break;
    case 6u: health_bar_keep(g); break;
    case 8u: health_bar_nothing(g); break;
    case 0x0Au: ride_armour_bar_start(g); break;
    case 0x0Cu: ride_armour_bar_show(g); break;
    default: break;
    }
}

ROUTINE(health_bar_start) {
    set_obj8(g, 0xE4u, 0x10u);
    set_obj8(g, 0xE5u, 0u);
    set_obj8(g, 0xE6u, 4u);
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) | 0x80u);
    reg_write8(g, 0x6200u, 0xAAu);
    reg_write8(g, 0x6201u, 0xAAu);
    reg_write8(g, 0x6202u, 0xAAu);
    reg_write8(g, 0x6203u, 0xAAu);
    uint16_t index = 0u;
    do {
        reg_write8(g, 0x6000u + index, 8u);
        reg_write8(g, 0x6001u + index, 0xE0u);
        reg_write8(g, 0x6002u + index, 0x80u);
        reg_write8(g, 0x6003u + index, 0x34u);
        index = index + 4u;
    } while (index != 0x0040u);
    reg_write8(g, 0x6001u, 0x50u);
    reg_write8(g, 0x6002u, 0x86u);
    health_bar_show(g);
}

ROUTINE(health_bar_show) {
    set_obj8(g, 0xE4u, 0x10u);
    set_obj8(g, 0xE5u, 0u);
    set_obj8(g, 0xE6u, 4u);
    set_obj8(g, OBJ_VISIBLE, ram8(g, WRAM_MAX_HEALTH));
    set_obj8(g, OBJ_GROUP, 0xFFu);
    set_obj8(g, OBJ_ATTR, 9u);
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x80u) == 0u) {
        health_bar_keep(g);
        return;
    }
    uint8_t value = 0u;
    if ((ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) < ram8(g, WRAM_MAX_HEALTH)) {
        value = ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu;
    } else {
        set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_MAX_HEALTH));
        value = ram8(g, WRAM_MAX_HEALTH);
    }
    set_obj8(g, OBJ_ACTIVE, value);
    set_obj8(g, OBJ_STATE, 0x40u);
    uint16_t index = 4u;
    uint16_t index_2 = 0u;
    for (;;) {
        if (obj8(g, OBJ_ACTIVE) == 0u) {
            index_2 = index;
            break;
        }
        add_obj8(g, OBJ_ACTIVE, -8);
        if ((obj8(g, OBJ_ACTIVE) & 0x80u) == 0u) {
            reg_write8(g, 0x6001u + index, obj8(g, OBJ_STATE));
            add_obj8(g, OBJ_STATE, -16);
            reg_write8(g, 0x6002u + index, 0x80u);
            index = index + 4u;
            continue;
        }
        set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) << 1);
        reg_write8(g, 0x6001u + index, obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE));
        set_obj8(g, OBJ_STATE, (obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE)) - 0x10u);
        reg_write8(g, 0x6002u + index, 0x80u);
        index_2 = index + 4u;
        break;
    }
    set_mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP), mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP)) & 0x7Fu);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_VISIBLE) - mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP)));
    uint16_t index_3 = index_2;
    for (;;) {
        add_obj8(g, OBJ_ACTIVE, -8);
        if ((obj8(g, OBJ_ACTIVE) & 0x80u) != 0u) {
            break;
        }
        reg_write8(g, 0x6001u + index_3, obj8(g, OBJ_STATE));
        add_obj8(g, OBJ_STATE, -16);
        reg_write8(g, 0x6002u + index_3, 0x82u);
        index_3 = index_3 + 4u;
    }
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) << 1);
    reg_write8(g, 0x6001u + index_3, obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE));
    set_obj8(g, OBJ_STATE, (obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE)) - 0x10u);
    reg_write8(g, 0x6002u + index_3, 0x82u);
    reg_write8(g, 0x6001u + (uint16_t)(index_3 + 4u), obj8(g, OBJ_STATE));
    reg_write8(g, 0x6002u + (uint16_t)(index_3 + 4u), 0x84u);
}

ROUTINE(ride_armour_bar_start) {
    set_obj8(g, 0xE4u, 0x10u);
    set_obj8(g, 0xE5u, 0u);
    set_obj8(g, 0xE6u, 4u);
    set_ram8(g, WRAM_VEHICLE_HEALTH, ram8(g, WRAM_VEHICLE_HEALTH) | 0x80u);
    set_ram8(g, WRAM_PLAYER_HEALTH, ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu);
    reg_write8(g, 0x6200u, 0xAAu);
    reg_write8(g, 0x6201u, 0xAAu);
    reg_write8(g, 0x6202u, 0xAAu);
    reg_write8(g, 0x6203u, 0xAAu);
    uint16_t index = 0u;
    do {
        reg_write8(g, 0x6000u + index, 8u);
        reg_write8(g, 0x6001u + index, 0xE0u);
        reg_write8(g, 0x6002u + index, 0x80u);
        reg_write8(g, 0x6003u + index, 0x34u);
        index = index + 4u;
    } while (index != 0x0040u);
    reg_write8(g, 0x6001u, 0x50u);
    reg_write8(g, 0x6002u, 0x86u);
    ride_armour_bar_show(g);
}

ROUTINE(ride_armour_bar_show) {
    set_obj8(g, 0xE4u, 0x10u);
    set_obj8(g, 0xE5u, 0u);
    set_obj8(g, 0xE6u, 4u);
    set_obj8(g, OBJ_VISIBLE, 0x20u);
    set_obj8(g, OBJ_GROUP, 0xEFu);
    set_obj8(g, OBJ_ATTR, 0x0Cu);
    if ((ram8(g, WRAM_VEHICLE_HEALTH) & 0x80u) == 0u) {
        health_bar_keep(g);
        return;
    }
    uint8_t value = 0u;
    if ((ram8(g, WRAM_VEHICLE_HEALTH) & 0x7Fu) < obj8(g, OBJ_VISIBLE)) {
        value = ram8(g, WRAM_VEHICLE_HEALTH) & 0x7Fu;
    } else {
        set_ram8(g, WRAM_VEHICLE_HEALTH, obj8(g, OBJ_VISIBLE));
        value = ram8(g, WRAM_VEHICLE_HEALTH);
    }
    set_obj8(g, OBJ_ACTIVE, value);
    set_obj8(g, OBJ_STATE, 0x40u);
    uint16_t index = 4u;
    uint16_t index_2 = 0u;
    for (;;) {
        if (obj8(g, OBJ_ACTIVE) == 0u) {
            index_2 = index;
            break;
        }
        add_obj8(g, OBJ_ACTIVE, -8);
        if ((obj8(g, OBJ_ACTIVE) & 0x80u) == 0u) {
            reg_write8(g, 0x6001u + index, obj8(g, OBJ_STATE));
            add_obj8(g, OBJ_STATE, -16);
            reg_write8(g, 0x6002u + index, 0x80u);
            index = index + 4u;
            continue;
        }
        set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) << 1);
        reg_write8(g, 0x6001u + index, obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE));
        set_obj8(g, OBJ_STATE, (obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE)) - 0x10u);
        reg_write8(g, 0x6002u + index, 0x80u);
        index_2 = index + 4u;
        break;
    }
    set_mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP), mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP)) & 0x7Fu);
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_VISIBLE) - mem8(g, 0x060000u + (uint32_t)obj16(g, OBJ_GROUP)));
    uint16_t index_3 = index_2;
    for (;;) {
        add_obj8(g, OBJ_ACTIVE, -8);
        if ((obj8(g, OBJ_ACTIVE) & 0x80u) != 0u) {
            break;
        }
        reg_write8(g, 0x6001u + index_3, obj8(g, OBJ_STATE));
        add_obj8(g, OBJ_STATE, -16);
        reg_write8(g, 0x6002u + index_3, 0x82u);
        index_3 = index_3 + 4u;
    }
    set_obj8(g, OBJ_ACTIVE, obj8(g, OBJ_ACTIVE) << 1);
    reg_write8(g, 0x6001u + index_3, obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE));
    set_obj8(g, OBJ_STATE, (obj8(g, OBJ_STATE) - obj8(g, OBJ_ACTIVE)) - 0x10u);
    reg_write8(g, 0x6002u + index_3, 0x82u);
    reg_write8(g, 0x6001u + (uint16_t)(index_3 + 4u), obj8(g, OBJ_STATE));
    reg_write8(g, 0x6002u + (uint16_t)(index_3 + 4u), 0x84u);
}

ROUTINE(health_bar_nothing) {
    (void)g;
}

ROUTINE(health_bar_keep) {
    set_bar_area(g, 0x10u, 4u);
}

ROUTINE(health_bar_hide) {
    hide_sprites(g, HEALTH_SPRITES, 8u);
    set_ram8(g, WRAM_HEALTH_BAR_STATE, 4u);
    health_bar_keep(g);
}

ROUTINE(update_weapon_bar) {
    g->a = ram8(g, WRAM_WEAPON_BAR_STATE);
    switch (ram8(g, WRAM_WEAPON_BAR_STATE)) {
    case 0u: weapon_bar_start(g); break;
    case 2u: weapon_bar_show(g); break;
    case 4u: weapon_bar_hide(g); break;
    case 6u: weapon_bar_nothing(g); break;
    default: break;
    }
}

ROUTINE(weapon_bar_start) {
    uint16_t value_2 = (high_byte(g->a) << 8) | ram8(g, WRAM_PLAYER_WEAPON);
    if (value_2 == 0u) {
        set_ram8(g, WRAM_WEAPON_BAR_STATE, 6u);
        return;
    }
    uint8_t value = 0u;
    if (ram8(g, WRAM_PLAYER_WEAPON) == 0x12u) {
        value = 0x34u;
    } else {
        value = 0x36u;
    }
    set_obj8(g, OBJ_VISIBLE, value);
    set_ram8(g, WRAM_SUB_TANKS + 3u + value_2, ram8(g, WRAM_SUB_TANKS + 3u + value_2) | 0x80u);
    uint16_t index = 0u;
    do {
        reg_write8(g, 0x601Cu + index, 0x18u);
        reg_write8(g, 0x601Du + index, 0xE0u);
        reg_write8(g, 0x601Eu + index, 0x80u);
        reg_write8(g, 0x601Fu + index, obj8(g, OBJ_VISIBLE));
        index = index + 4u;
    } while (index != 0x0024u);
    reg_write8(g, 0x601Du, 0x50u);
    reg_write8(g, 0x601Eu, 0xACu);
    g->a = (high_byte(g->a) << 8) | 0xACu;
    weapon_bar_show(g);
}

ROUTINE(weapon_bar_nothing) {
    (void)g;
}

ROUTINE(weapon_bar_show) {
    uint32_t stored = WEAPON_ENERGY + ram8(g, WRAM_PLAYER_WEAPON);
    uint8_t energy = ram8(g, stored);
    if (!(energy & REDRAW)) {
        return;
    }
    energy &= 0x3Fu;
    if (energy >= FULL_WEAPON) {
        set_ram8(g, stored, DRAWN | FULL_WEAPON);
        energy = FULL_WEAPON;
    }
    Bar bar = {WEAPON_SPRITES, 4u, FIRST_Y};
    fill_full(g, &bar, energy);
    energy = (uint8_t)((ram8(g, stored) & 0x7Fu) | DRAWN);
    set_ram8(g, stored, energy);
    set_obj8(g, BAR_STORED, energy & 0x3Fu);
    fill_empty(g, &bar, (uint8_t)(FULL_WEAPON - (energy & 0x3Fu)));
}

ROUTINE(weapon_bar_hide) {
    hide_sprites(g, WEAPON_SPRITES + 4u, 8u);
    set_ram8(g, WRAM_WEAPON_BAR_STATE, 4u);
}

ROUTINE(boss_bar_nothing) {
    (void)g;
}

ROUTINE(boss_bar_show) {
    uint16_t boss = ram16(g, WRAM_BOSS_OBJECT);
    uint16_t stored = (uint16_t)(boss + BOSS_HEALTH);
    uint8_t health = ram8(g, stored);
    if (!(health & REDRAW)) {
        return;
    }
    Bar bar = {BOSS_SPRITES, 4u, FIRST_Y};
    fill_full(g, &bar, health & 0x7Fu);
    set_ram8(g, stored, ram8(g, stored) & 0x7Fu);
    fill_empty(g, &bar, (uint8_t)(BOSS_MAX - ram8(g, stored)));
}

ROUTINE(boss_bar_start) {
    for (uint32_t i = 3u; i < 6u; i++) {
        sprite_byte(g, HIGH_TABLE + i, 0xAAu);
    }
    place_sprites(g, BOSS_SPRITES, 8u, 0xE8u, TILE_PALETTE);
    sprite_byte(g, BOSS_SPRITES + 1u, 0x50u);
    sprite_byte(g, BOSS_SPRITES + 2u, 0xAAu);
    uint16_t stored = (uint16_t)(ram16(g, WRAM_BOSS_OBJECT) + BOSS_HEALTH);
    set_ram8(g, stored, ram8(g, stored) | REDRAW);
    boss_bar_show(g);
}

ROUTINE(boss_bar_remove) {
    hide_sprites(g, BOSS_SPRITES, 7u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 0u);
    set_ram16(g, WRAM_BOSS_OBJECT, 0u);
}

ROUTINE(boss_bar_hide) {
    hide_sprites(g, BOSS_SPRITES, 7u);
    set_ram8(g, WRAM_BOSS_BAR_STATE, 8u);
}

ROUTINE(update_boss_bar) {
    if (ram16(g, WRAM_BOSS_OBJECT) == 0u) {
        return;
    }
    set_bar_area(g, 0x18u, 6u);
    switch (ram8(g, WRAM_BOSS_BAR_STATE)) {
    case 0u: boss_bar_start(g); break;
    case 2u: boss_bar_show(g); break;
    case 4u: boss_bar_remove(g); break;
    case 6u: boss_bar_hide(g); break;
    default: break;
    }
}
