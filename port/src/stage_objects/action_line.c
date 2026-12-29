#include "stage_objects/common.h"

ROUTINE(compare_player_to_action_line) {
    g->x = obj8(g, OBJ_PARAM);
    g->x = table16(g, COMPARE_PLAYER_TO_ACTION_LINE_DATA, g->x) & 0xFFu;
    g->n = negative16((uint32_t)ram16(g, WRAM_PLAYER_ACTIVE + g->x) - obj16(g, g->x));
}

ROUTINE(action_line_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: action_line_before(g); break;
    case 2u: action_line_after(g); break;
    default: break;
    }
}

ROUTINE(action_line_start) {
    g->x = 2u;
    set_obj8(g, OBJ_STATE, 2u);
    compare_player_to_action_line(g);
    if (g->n) {
        g->x = 2u;
        set_obj8(g, OBJ_SUB_STATE, 2u);
    }
    action_line_run(g);
}

ROUTINE(update_action_line) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: action_line_start(g); break;
    case 2u: action_line_run(g); break;
    default: break;
    }
    remove_if_far(g);
}

ROUTINE(action_line_before) {
    compare_player_to_action_line(g);
    if (g->n) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        switch ((uint8_t)(obj16(g, OBJ_PARAM) << 1)) {
        case 0u: set_back_layer_seahorse_a(g); break;
        case 2u:
        case 4u: set_back_layer_seahorse_c(g); break;
        case 6u: set_back_layer_buffalo_a(g); break;
        case 8u: set_back_layer_buffalo_b(g); break;
        case 0x0Au:
        case 0x0Cu: set_back_layer_buffalo_d(g); break;
        case 0x0Eu: set_back_layer_opening_a(g); break;
        case 0x10u: set_back_layer_opening_b(g); break;
        case 0x12u:
        case 0x14u: set_back_layer_opening_d(g); break;
        case 0x16u: set_back_layer_hornet_a(g); break;
        case 0x18u: set_back_layer_hornet_b(g); break;
        case 0x1Au: set_back_layer_hornet_c(g); break;
        case 0x1Cu: set_back_layer_beetle_a(g); break;
        case 0x1Eu: set_back_layer_beetle_b(g); break;
        case 0x20u: set_back_layer_catfish_a(g); break;
        case 0x22u: set_back_layer_catfish_b(g); break;
        case 0x24u: set_back_layer_catfish_c(g); break;
        case 0x26u: set_back_layer_catfish_d(g); break;
        case 0x28u: set_back_layer_crawfish_a(g); break;
        case 0x2Au: set_back_layer_crawfish_b(g); break;
        case 0x2Cu: set_back_layer_crawfish_c(g); break;
        case 0x2Eu: set_back_layer_tiger_a(g); break;
        case 0x30u: set_back_layer_tiger_b(g); break;
        case 0x32u: set_back_layer_tiger_c(g); break;
        case 0x34u: set_back_layer_tiger_d(g); break;
        case 0x36u: set_back_layer_rhino_a(g); break;
        case 0x38u:
        case 0x52u: set_back_layer_rhino_d(g); break;
        case 0x3Au: set_back_layer_rhino_e(g); break;
        case 0x3Cu: set_back_layer_rhino_f(g); break;
        case 0x3Eu: set_back_layer_factory_a(g); break;
        case 0x40u: set_back_layer_factory_b(g); break;
        case 0x42u: set_back_layer_factory_c(g); break;
        case 0x44u: set_back_layer_factory_d(g); break;
        case 0x46u: set_back_layer_doppler_1_a(g); break;
        case 0x48u: set_back_layer_doppler_1_b(g); break;
        case 0x4Au:
        case 0x4Cu: set_back_layer_doppler_1_c(g); break;
        case 0x4Eu: set_back_layer_doppler_3_a(g); break;
        case 0x50u: set_back_layer_factory_e(g); break;
        case 0x54u: set_back_layer_rhino_b(g); break;
        case 0x56u: set_back_layer_doppler_2_a(g); break;
        case 0x58u: set_back_layer_doppler_2_b(g); break;
        default: break;
        }
    }
}

ROUTINE(action_line_after) {
    compare_player_to_action_line(g);
    if (!g->n) {
        set_obj16(g, OBJ_SUB_STATE, 0u);
        switch ((uint8_t)(obj16(g, OBJ_PARAM) << 1)) {
        case 0u:
        case 2u: set_back_layer_seahorse_b(g); break;
        case 4u: set_back_layer_seahorse_d(g); break;
        case 6u: set_back_layer_buffalo_b(g); break;
        case 8u:
        case 0x0Au: set_back_layer_buffalo_c(g); break;
        case 0x0Cu: set_back_layer_buffalo_e(g); break;
        case 0x0Eu: set_back_layer_opening_b(g); break;
        case 0x10u:
        case 0x12u: set_back_layer_opening_c(g); break;
        case 0x14u: set_back_layer_opening_e(g); break;
        case 0x16u: set_back_layer_hornet_b(g); break;
        case 0x18u: set_back_layer_hornet_c(g); break;
        case 0x1Au: set_back_layer_hornet_d(g); break;
        case 0x1Cu: set_back_layer_beetle_b(g); break;
        case 0x1Eu: set_back_layer_beetle_c(g); break;
        case 0x20u: set_back_layer_catfish_b(g); break;
        case 0x22u: set_back_layer_catfish_c(g); break;
        case 0x24u: set_back_layer_catfish_d(g); break;
        case 0x26u: set_back_layer_catfish_e(g); break;
        case 0x28u: set_back_layer_crawfish_b(g); break;
        case 0x2Au: set_back_layer_crawfish_c(g); break;
        case 0x2Cu: set_back_layer_crawfish_d(g); break;
        case 0x2Eu: set_back_layer_tiger_b(g); break;
        case 0x30u: set_back_layer_tiger_c(g); break;
        case 0x32u: set_back_layer_tiger_d(g); break;
        case 0x34u: set_back_layer_tiger_e(g); break;
        case 0x36u: set_back_layer_rhino_b(g); break;
        case 0x38u:
        case 0x54u: set_back_layer_rhino_c(g); break;
        case 0x3Au: set_back_layer_rhino_f(g); break;
        case 0x3Cu: set_back_layer_rhino_g(g); break;
        case 0x3Eu: set_back_layer_factory_b(g); break;
        case 0x40u: set_back_layer_factory_c(g); break;
        case 0x42u: set_back_layer_factory_d(g); break;
        case 0x44u: set_back_layer_factory_e(g); break;
        case 0x46u: set_back_layer_doppler_1_b(g); break;
        case 0x48u: set_back_layer_doppler_1_c(g); break;
        case 0x4Au: set_back_layer_doppler_1_d(g); break;
        case 0x4Cu: set_back_layer_doppler_1_e(g); break;
        case 0x4Eu: set_back_layer_doppler_3_b(g); break;
        case 0x50u: set_back_layer_factory_f(g); break;
        case 0x52u: set_back_layer_rhino_e(g); break;
        case 0x56u: set_back_layer_doppler_2_b(g); break;
        case 0x58u: set_back_layer_doppler_2_c(g); break;
        default: break;
        }
    }
}
