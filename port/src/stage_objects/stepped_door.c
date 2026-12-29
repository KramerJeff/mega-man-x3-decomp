#include "helpers.h"

ROUTINE(update_stepped_door) {
    switch (obj8(g, OBJ_STATE)) {
    case 0u: stepped_door_start(g); break;
    case 2u: stepped_door_run(g); break;
    case 4u: stepped_door_remove(g); break;
    default: break;
    }
}

ROUTINE(stepped_door_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj16(g, OBJ_HITBOX, (uint16_t)STEPPED_DOOR_START_DATA);
    stepped_door_run(g);
}

ROUTINE(stepped_door_run) {
    switch (obj8(g, OBJ_SUB_STATE)) {
    case 0u: stepped_door_wait_front(g); break;
    case 2u: stepped_door_open(g); break;
    case 4u: stepped_door_wait_back(g); break;
    case 6u: stepped_door_close(g); break;
    default: break;
    }
}

ROUTINE(stepped_door_wait_front) {
    uint16_t second = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 2u);
        set_obj16(g, OBJ_HITBOX, (uint16_t)STEPPED_DOOR_WAIT_FRONT_DATA);
    }
    g->y = (uint8_t)second;
}

ROUTINE(stepped_door_open) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_HEALTH, 3u);
        set_obj8(g, OBJ_DAMAGE, 1u);
        return;
    }
    add_obj8(g, OBJ_DAMAGE, -1);
    uint8_t index = 0u;
    if (obj8(g, OBJ_DAMAGE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_HEALTH, -1);
        if (obj8(g, OBJ_HEALTH) == 0u) {
            set_obj8(g, OBJ_SUB_STATE, 4u);
            set_obj8(g, OBJ_STEP, 0u);
        }
        set_obj8(g, OBJ_DAMAGE, 8u);
        play_sound_here(g, 0x0Cu);
        set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
        uint16_t value = 0u;
        if ((rom8(g, STEPPED_DOOR_OPEN_DATA + obj8(g, OBJ_HEALTH)) & 0x80u) == 0u) {
            value = rom8(g, STEPPED_DOOR_OPEN_DATA + obj8(g, OBJ_HEALTH));
        } else {
            value = rom8(g, STEPPED_DOOR_OPEN_DATA + obj8(g, OBJ_HEALTH)) | 0xFF00u;
        }
        set_ram16(g, 0x002Eu, value + obj16(g, OBJ_Y));
        set_a8(g, 9u);
        change_blocks_at(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(stepped_door_wait_back) {
    uint16_t second = g->y;
    g->x = 0x09D8u;
    check_overlap(g);
    if (g->c) {
        set_obj8(g, OBJ_SUB_STATE, 6u);
    }
    g->y = (uint8_t)second;
}

ROUTINE(stepped_door_close) {
    if (obj8(g, OBJ_STEP) == 0u) {
        add_obj8(g, OBJ_STEP, 1);
        set_obj8(g, OBJ_HEALTH, 0xFFu);
        set_obj8(g, OBJ_DAMAGE, 1u);
        return;
    }
    add_obj8(g, OBJ_DAMAGE, -1);
    uint8_t index = 0u;
    if (obj8(g, OBJ_DAMAGE) != 0u) {
        index = (uint8_t)g->y;
    } else {
        add_obj8(g, OBJ_HEALTH, 1);
        if (obj8(g, OBJ_HEALTH) == 2u) {
            set_obj8(g, OBJ_STATE, 4u);
        }
        set_obj8(g, OBJ_DAMAGE, 8u);
        play_sound_here(g, 0x0Cu);
        set_ram16(g, 0x002Cu, obj16(g, OBJ_X));
        uint16_t value = 0u;
        if ((rom8(g, STEPPED_DOOR_OPEN_DATA + obj8(g, OBJ_HEALTH)) & 0x80u) == 0u) {
            value = rom8(g, STEPPED_DOOR_OPEN_DATA + obj8(g, OBJ_HEALTH));
        } else {
            value = rom8(g, STEPPED_DOOR_OPEN_DATA + obj8(g, OBJ_HEALTH)) | 0xFF00u;
        }
        set_ram16(g, 0x002Eu, value + obj16(g, OBJ_Y));
        set_a8(g, 0x0Au);
        change_blocks_at(g);
        index = (uint8_t)g->y;
    }
    g->y = index;
}

ROUTINE(stepped_door_remove) {
    remove_object(g);
}
