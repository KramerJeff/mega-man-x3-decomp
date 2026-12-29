#include "helpers.h"

ROUTINE(update_camera_zone) {
    uint8_t own_bank = g->db;
    g->db = 3u;
    switch (obj8(g, OBJ_STATE)) {
    case 0u: camera_zone_start(g); break;
    case 2u: camera_zone_run(g); break;
    default: break;
    }
    camera_zone_check_far(g);
    g->db = own_bank;
}

ROUTINE(camera_zone_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_ram16(g, 0u, obj8(g, OBJ_PARAM) << 1);
    set_obj16(g, OBJ_X_SUB, near16(g, (uint16_t)(rom16(g, CAMERA_ZONE_START_DATA + (uint16_t)(ram8(g, WRAM_STAGE) << 1)) + ram16(g, 0u))));
    camera_zone_run(g);
}

ROUTINE(camera_zone_run) {
    uint16_t index_3 = 0u;
    if (ram16(g, WRAM_PLAYER_X) >= near16(g, obj16(g, OBJ_X_SUB))) {
        index_3 = g->y;
    } else if (ram16(g, WRAM_PLAYER_X) < near16(g, obj16(g, OBJ_X_SUB) + OBJ_SUB_STATE)) {
        index_3 = g->y;
    } else if (ram16(g, WRAM_PLAYER_Y) >= near16(g, obj16(g, OBJ_X_SUB) + OBJ_X_SUB)) {
        index_3 = g->y;
    } else if (ram16(g, WRAM_PLAYER_Y) < near16(g, obj16(g, OBJ_X_SUB) + OBJ_X + 1u)) {
        index_3 = g->y;
    } else {
        set_ram16(g, WRAM_CAMERA_Y + 2u, 2u);
        uint16_t index = obj16(g, OBJ_X_SUB);
        uint16_t index_2 = g->y;
        while (near8(g, index + OBJ_Y) != 0u) {
            uint16_t value = (near8(g, index + OBJ_Y) - 1u) << 2;
            set_near16(g, rom16(g, CAMERA_ZONE_RUN_DATA + value), rom16(g, CAMERA_ZONE_RUN_DATA_2 + value));
            index = index + 1u;
            index_2 = value;
        }
        index_3 = index_2;
    }
    g->y = (uint8_t)index_3;
}

ROUTINE(camera_zone_check_far) {
    uint16_t second = g->y;
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_X) - 0x0040u);
    set_obj16(g, OBJ_X + 1u, ram16(g, WRAM_CAMERA_X) + 0x0140u);
    if (((uint16_t)(near16(g, obj16(g, OBJ_X_SUB)) - obj16(g, OBJ_Y)) & 0x8000u) == 0u && (((uint16_t)(near16(g, obj16(g, OBJ_X_SUB)) - obj16(g, OBJ_X + 1u)) & 0x8000u) != 0u || ((uint16_t)(near16(g, obj16(g, OBJ_X_SUB) + OBJ_SUB_STATE) - obj16(g, OBJ_X + 1u)) & 0x8000u) != 0u)) {
        set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) - 0x0040u);
        set_obj16(g, OBJ_X + 1u, ram16(g, WRAM_CAMERA_Y) + 0x0140u);
        if (((uint16_t)(near16(g, obj16(g, OBJ_X_SUB) + OBJ_X_SUB) - obj16(g, OBJ_Y)) & 0x8000u) == 0u && (((uint16_t)(near16(g, obj16(g, OBJ_X_SUB) + OBJ_X_SUB) - obj16(g, OBJ_X + 1u)) & 0x8000u) != 0u || ((uint16_t)(near16(g, obj16(g, OBJ_X_SUB) + OBJ_X + 1u) - obj16(g, OBJ_X + 1u)) & 0x8000u) != 0u)) {
            g->y = (uint8_t)g->y;
            return;
        }
    }
    remove_and_respawn(g);
    g->y = (uint8_t)second;
}

ROUTINE(set_back_layer_seahorse_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0180u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_seahorse_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0200u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFF00u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_seahorse_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFE00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0500u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_seahorse_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0100u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFF00u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_buffalo_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0300u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
}

ROUTINE(set_back_layer_buffalo_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0080u);
}

ROUTINE(set_back_layer_buffalo_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFC00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0180u);
}

ROUTINE(set_back_layer_buffalo_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0380u);
}

ROUTINE(set_back_layer_buffalo_e) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xF580u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0580u);
}

ROUTINE(set_back_layer_opening_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFE00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
}

ROUTINE(set_back_layer_opening_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFF00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFD00u);
}

ROUTINE(set_back_layer_opening_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFE00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFE00u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_opening_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFF80u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0180u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_opening_e) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0180u);
}

ROUTINE(set_back_layer_hornet_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFD80u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
}

ROUTINE(set_back_layer_hornet_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFE00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFFE0u);
}

ROUTINE(set_back_layer_hornet_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xF480u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFE80u);
}

ROUTINE(set_back_layer_hornet_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xF200u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFDA0u);
}

ROUTINE(set_back_layer_beetle_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFB80u);
}

ROUTINE(set_back_layer_beetle_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0100u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFB80u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_beetle_c) {
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Cu);
}

ROUTINE(set_back_layer_catfish_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFF80u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFC00u);
}

ROUTINE(set_back_layer_catfish_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0280u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFD00u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_catfish_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0480u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_catfish_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0680u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xF600u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_catfish_e) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0680u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xF900u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_crawfish_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
}

ROUTINE(set_back_layer_crawfish_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0280u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFD00u);
}

ROUTINE(set_back_layer_crawfish_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
}

ROUTINE(set_back_layer_crawfish_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xF600u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0200u);
}

ROUTINE(set_back_layer_tiger_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0180u);
}

ROUTINE(set_back_layer_tiger_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0100u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0100u);
}

ROUTINE(set_back_layer_tiger_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFD00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0300u);
}

ROUTINE(set_back_layer_tiger_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFC80u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0280u);
}

ROUTINE(set_back_layer_tiger_e) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFD80u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFC00u);
}

ROUTINE(set_back_layer_rhino_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFA00u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_rhino_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0280u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFD00u);
}

ROUTINE(set_back_layer_rhino_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFC00u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_rhino_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0280u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_rhino_e) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFA00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFF80u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x10u);
}

ROUTINE(set_back_layer_rhino_f) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x0Eu);
}

ROUTINE(set_back_layer_rhino_g) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xF300u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 4u);
}

ROUTINE(set_back_layer_factory_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0380u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_factory_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFD00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0100u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x10u);
}

ROUTINE(set_back_layer_factory_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFF80u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_factory_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0100u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_factory_e) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xFD00u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0200u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x10u);
}

ROUTINE(set_back_layer_factory_f) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0480u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0200u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 2u);
}

ROUTINE(set_back_layer_doppler_1_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0400u);
}

ROUTINE(set_back_layer_doppler_1_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0300u);
}

ROUTINE(set_back_layer_doppler_1_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0380u);
}

ROUTINE(set_back_layer_doppler_1_d) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xF900u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0380u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x10u);
}

ROUTINE(set_back_layer_doppler_1_e) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0xF900u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0x0200u);
    set_ram8(g, WRAM_BACK_LAYER_STATE, 0x10u);
}

ROUTINE(set_back_layer_doppler_3_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFF00u);
}

ROUTINE(set_back_layer_doppler_3_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFF80u);
}

ROUTINE(set_back_layer_doppler_2_a) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0xFF00u);
}

ROUTINE(set_back_layer_doppler_2_b) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0180u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
}

ROUTINE(set_back_layer_doppler_2_c) {
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_X, 0x0080u);
    set_ram16(g, WRAM_BACK_LAYER_OFFSET_Y, 0u);
}
