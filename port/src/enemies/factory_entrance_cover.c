#include "helpers.h"

ROUTINE(update_factory_entrance_cover) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u:
    case 2u:
    case 6u:
    case 8u:
    case 0x0Au: factory_entrance_cover_check(g); break;
    case 4u: factory_entrance_cover_remove(g); break;
    default: break;
    }
}

ROUTINE(factory_entrance_cover_check) {
    uint16_t second = g->y;
    factory_entrance_cover_count_weapons(g);
    uint8_t index = 0u;
    if ((int8_t)((uint8_t)g->a - 2u) >= 0 && (uint8_t)g->a != 8u && (ram8(g, WRAM_RIVALS_BEATEN) & 0x30u) == 0u) {
        index = second;
    } else {
        factory_entrance_cover_close(g);
        index = (uint8_t)g->y;
    }
    set_obj8(g, OBJ_STATE, 4u);
    g->y = index;
}

ROUTINE(factory_entrance_cover_remove) {
    remove_object(g);
}

ROUTINE(factory_entrance_cover_count_weapons) {
    uint8_t value = 0u;
    uint8_t index = 0x0Eu;
    uint8_t index_2 = (uint8_t)g->y;
    uint8_t index_3 = 0u;
    uint8_t value_2 = 0u;
    for (;;) {
        if ((ram8(g, WRAM_WEAPON_ENERGY + index) & 0x40u) == 0u) {
            value_2 = value;
            index_3 = index_2;
        } else {
            value_2 = value + 1u;
            index_3 = index_2;
        }
        index = index - 2u;
        if ((index & 0x80u) != 0u) {
            break;
        }
        value = value_2;
        index_2 = index_3;
    }
    set_a8(g, value_2);
    g->y = index_3;
}

ROUTINE(factory_entrance_cover_close) {
    set_ram16(g, 0x002Cu, 0x0C68u);
    set_ram16(g, 0x002Eu, 0x06C8u);
    set_a8(g, 7u);
    change_blocks_at(g);
}
