#include "effects/common.h"

ROUTINE(capsule_spark_fly) {
    if (obj16(g, OBJ_Y) >= obj16(g, OBJ_SPAWN_FLAG)) {
        set_obj8(g, OBJ_STATE, 4u);
    }
    move_brake_both(g);
}

ROUTINE(capsule_spark_throw) {
    set_obj8(g, OBJ_SUB_STATE, 2u);
    random(g);
    uint16_t spread = g->a & 0x07FFu;
    set_ram16(g, 0x0000u, spread);
    uint8_t at = (uint8_t)(obj8(g, OBJ_PARAM) * 2u);
    uint16_t speed = mem16(g, 0x060000u | ((CAPSULE_SPARK_THROW_DATA + at) & 0xFFFFu));
    set_obj16(g, OBJ_Y_SPEED, (uint16_t)(speed - spread));
    set_obj16(g, OBJ_SPAWN_FLAG, (uint16_t)(obj16(g, OBJ_Y) + 0x28u));
    set_obj16(g, OBJ_Y_ACCEL, 0x40u);
    start_anim(g, 3u);
    capsule_spark_fly(g);
}

ROUTINE(capsule_spark_run) {
    g->x = obj8(g, OBJ_SUB_STATE);
    switch (g->x) {
    case 0u: capsule_spark_throw(g); break;
    case 2u: capsule_spark_fly(g); break;
    default: break;
    }
    draw_on_screen(g);
}

ROUTINE(capsule_spark_remove) {
    remove_object(g);
}

ROUTINE(update_capsule_spark) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: capsule_spark_start(g); break;
    case 2u: capsule_spark_run(g); break;
    case 4u: capsule_spark_remove(g); break;
    default: break;
    }
}

ROUTINE(capsule_spark_start) {
    set_obj8(g, OBJ_STATE, 2u);
    set_obj8(g, OBJ_LAYER, 2u);
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_ACCEL, 0u);
    set_obj8(g, OBJ_SPRITE_SET, 0x88u);
    capsule_spark_run(g);
}
