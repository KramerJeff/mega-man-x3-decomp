#include "helpers.h"

ROUTINE(update_electric_barrier) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: electric_barrier_start(g); break;
    case 2u: electric_barrier_wait_for_signal(g); break;
    case 4u: electric_barrier_break(g); break;
    case 6u: electric_barrier_caught(g); break;
    case 8u: electric_barrier_resume(g); break;
    case 0x0Au: electric_barrier_stunned(g); break;
    default: break;
    }
}

ROUTINE(electric_barrier_start) {
    init_object(g);
    set_obj8(g, OBJ_LAYER, 0x0Cu);
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_SUB_STATE, 0u);
    set_ram8(g, 0x1CD90u, 0u);
    start_anim(g, 0u);
}

ROUTINE(electric_barrier_caught) {
    if ((obj8(g, 0x33u) & 0x80u) == 0u) {
        add_obj8(g, OBJ_INVULNERABLE, -1);
        if (obj8(g, OBJ_INVULNERABLE) != 0u) {
            electric_barrier_wait_for_signal(g);
            return;
        }
    }
    run_gravity_well_catch(g);
}

ROUTINE(electric_barrier_resume) {
    set_obj8(g, OBJ_STATE, 2u);
    electric_barrier_wait_for_signal(g);
}

ROUTINE(electric_barrier_stunned) {
    run_enemy_stun(g);
}

ROUTINE(electric_barrier_wait_for_signal) {
    uint8_t index = 0u;
    if (ram8(g, 0x1CD90u) == 0u) {
        index = (uint8_t)g->y;
    } else {
        draw_on_screen(g);
        set_obj8(g, 0x34u, 0x20u);
        set_obj8(g, OBJ_LAYER, 8u);
        start_anim(g, 0u);
        set_obj8(g, OBJ_STATE, 4u);
        set_obj8(g, OBJ_SUB_STATE, 0u);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(electric_barrier_next_step_unused) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
}

ROUTINE(electric_barrier_break) {
    uint16_t second_2 = g->y;
    draw_on_screen(g);
    add_obj8(g, 0x34u, -1);
    uint8_t index = 0u;
    if ((obj8(g, 0x34u) & 0x80u) == 0u) {
        index = second_2;
    } else {
        play_sound_centred(g, 0x2Cu);
        set_ram8(g, 0u, 2u);
        set_ram8(g, 1u, 0x2Bu);
        set_a8(g, 0u);
        spawn_own_debris(g);
        set_a8(g, 1u);
        spawn_own_debris(g);
        set_a8(g, 2u);
        spawn_own_debris(g);
        set_a8(g, 3u);
        spawn_own_debris(g);
        electric_barrier_clear_blocks(g);
        uint16_t second = g->y;
        remove_object(g);
        index = second;
    }
    g->y = index;
}

ROUTINE(electric_barrier_clear_blocks) {
    set_ram16(g, 0x002Cu, obj16(g, OBJ_X) - 0x0028u);
    set_ram16(g, 0x002Eu, obj16(g, OBJ_Y) - 0x0018u);
    set_a8(g, 2u);
    change_blocks_at(g);
}
