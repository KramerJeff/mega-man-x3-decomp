#include "helpers.h"

ROUTINE(draw_all_sprites_long) {
    uint16_t own_page = g->dp;
    g->dp = 0u;
    draw_all_sprites(g);
    g->dp = own_page;
}

ROUTINE(update_back_layer_long) {
    update_back_layer(g);
}

ROUTINE(draw_front_edges_long) {
    draw_front_edges(g);
}
