#include "helpers.h"

ROUTINE(update_layer_3_parallax) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: layer_3_parallax_start(g); break;
    case 2u: layer_3_parallax_run(g); break;
    case 4u: layer_3_parallax_remove(g); break;
    default: break;
    }
}

ROUTINE(layer_3_parallax_start) {
    list_same_small_objects(g);
    if ((uint8_t)g->y != 0u) {
        remove_and_respawn(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_STEP, 1u);
    set_ram16(g, WRAM_BG3_Y, 0u);
    set_ram16(g, WRAM_BG3_X, 0u);
    set_obj16(g, OBJ_X, 0u);
    set_obj16(g, OBJ_Y, 0u);
    layer_3_parallax_open_hdma(g);
}

ROUTINE(layer_3_parallax_remove) {
    set_ram8(g, WRAM_HDMA_CHANNELS + obj8(g, OBJ_SUB_STATE), 0u);
    remove_and_respawn(g);
}

ROUTINE(layer_3_parallax_run) {
    if (ram16(g, WRAM_CAMERA_X) >= 0x0B00u && ram16(g, WRAM_CAMERA_X) < 0x1680u) {
        layer_3_parallax_build_table(g);
        return;
    }
    set_obj8(g, OBJ_STATE, 4u);
}

ROUTINE(layer_3_parallax_build_table) {
    set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 1u);
    set_ram16(g, WRAM_BG3_X, (uint16_t)(ram16(g, WRAM_CAMERA_X) - 0x0B00u) >> 1);
    set_ram16(g, 2u, ram16(g, WRAM_BG3_X));
    set_ram16(g, 0x0962u, ram16(g, WRAM_BG3_X));
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 1u, (obj16(g, OBJ_X) >> 1) + ram16(g, 2u));
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 6u, (obj16(g, OBJ_X) >> 2) + ram16(g, 2u));
    uint16_t value_3 = obj16(g, OBJ_X) >> 3;
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 11u, value_3 + ram16(g, 2u));
    set_ram16(g, 0u, ram16(g, WRAM_CAMERA_Y) - 0x0400u);
    set_ram16(g, 0x0964u, ram16(g, WRAM_CAMERA_Y) + 0xFA58u);
    uint16_t value_2 = ram16(g, 0u);
    set_ram16(g, 0u, value_2 >> 4);
    uint16_t value = value_2 >> 5;
    set_ram16(g, 2u, value);
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 3u, ram16(g, 0u));
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 8u, ram16(g, 0u) + ram16(g, 0u));
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 13u, ram16(g, WRAM_WINDOW_BOX_TABLE + 8u) + ram16(g, 0u));
    set_ram8(g, WRAM_WINDOW_BOX_TABLE, 0x20u - ram8(g, 0u));
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 5u, ram8(g, WRAM_WINDOW_BOX_TABLE));
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 10u, ram8(g, WRAM_WINDOW_BOX_TABLE));
    set_ram8(g, WRAM_WINDOW_BOX_TABLE + 15u, 1u);
    set_ram8(g, 0x0966u, 0u);
    g->y = (uint8_t)value_3;
}

ROUTINE(layer_3_parallax_open_hdma) {
    uint8_t index = 0u;
    while (ram8(g, WRAM_HDMA_CHANNELS + index) != 0u) {
        index = index + 7u;
    }
    set_obj8(g, OBJ_SUB_STATE, index);
    set_ram8(g, WRAM_HDMA_CHANNELS + 1u + index, 3u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 2u + index, 0x11u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 3u + index, 2u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 4u + index, 9u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 5u + index, 0u);
    set_ram8(g, WRAM_HDMA_CHANNELS + 6u + index, 0u);
    add_ram8(g, WRAM_HDMA_CHANNELS + index, 1);
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 3u, 0u);
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 8u, 0u);
    set_ram16(g, WRAM_WINDOW_BOX_TABLE + 13u, 0u);
    set_ram16(g, 0x0964u, 0u);
}
