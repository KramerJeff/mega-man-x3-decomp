#include "effects/common.h"

#define SPARK_SHOT OBJ_Y_ACCEL
#define SWINGS_RIGHT 0x01u
#define SWINGS_BACK 0x02u

ROUTINE(update_weaving_spark) {
    g->x = obj8(g, OBJ_STATE);
    switch (g->x) {
    case 0u: weaving_spark_start(g); break;
    case 2u: weaving_spark_run(g); break;
    default: break;
    }
}

ROUTINE(weaving_spark_start) {
    switch (obj8(g, OBJ_PARAM)) {
    case 0u: weaving_spark_start_from_shot(g); break;
    default: break;
    }
}

ROUTINE(weaving_spark_start_from_shot) {
    set_obj8(g, OBJ_SUB_STATE, rom8(g, WEAVING_SPARK_START_FROM_SHOT_DATA + (obj8(g, OBJ_STEP) & 1u)));
    set_obj16(g, OBJ_X_SPEED, 0u);
    set_obj16(g, OBJ_Y_SPEED, rom16(g, WEAVING_SPARK_START_FROM_SHOT_DATA_2 + (uint8_t)(obj8(g, OBJ_STEP) << 1)));
    uint16_t value = 0u;
    if ((rom16(g, WEAVING_SPARK_START_FROM_SHOT_DATA_2 + (uint8_t)(obj8(g, OBJ_STEP) << 1)) & 0x8000u) == 0u) {
        value = 0xFFF8u;
    } else {
        value = 8u;
    }
    set_obj16(g, OBJ_X, value + obj16(g, OBJ_X));
    set_obj8(g, OBJ_STATE, 2u);
    g->a = (high_byte(obj16(g, OBJ_X)) << 8) | 8u;
    set_anim(g);
    weaving_spark_run(g);
}

static void swing(Game *g, uint32_t speed_field, uint8_t direction, uint16_t limit, uint16_t step) {
    uint16_t speed = obj16(g, speed_field);
    if (speed == limit) {
        set_obj8(g, OBJ_SUB_STATE, obj8(g, OBJ_SUB_STATE) ^ direction);
    } else {
        set_obj16(g, speed_field, speed + step);
    }
}

static void swing_across(Game *g) {
    if ((obj8(g, OBJ_SUB_STATE) & SWINGS_RIGHT) != 0u) {
        swing(g, OBJ_X_SPEED, SWINGS_RIGHT, 0x0100u, 0x0020u);
    } else {
        swing(g, OBJ_X_SPEED, SWINGS_RIGHT, 0xFF00u, 0xFFE0u);
    }
}

static void swing_up_and_down(Game *g) {
    uint8_t row = (obj8(g, OBJ_STEP) & 0x1Eu) << 1;
    if ((obj8(g, OBJ_SUB_STATE) & SWINGS_BACK) != 0u) {
        swing(g, OBJ_Y_SPEED, SWINGS_BACK, rom16(g, WEAVING_SPARK_RUN_DATA + row), rom16(g, WEAVING_SPARK_RUN_DATA_3 + row));
    } else {
        swing(g, OBJ_Y_SPEED, SWINGS_BACK, rom16(g, WEAVING_SPARK_START_FROM_SHOT_DATA_2 + row), rom16(g, WEAVING_SPARK_RUN_DATA_2 + row));
    }
}

ROUTINE(weaving_spark_run) {
    add_obj16(g, OBJ_X, (obj8(g, OBJ_ATTR) & 0x40u) != 0u ? 4 : -4);
    if (near8(g, obj16(g, SPARK_SHOT) + OBJ_STATE) == 4u) {
        remove_object(g);
        return;
    }
    move_object(g);
    swing_across(g);
    swing_up_and_down(g);
    set_obj8(g, OBJ_LAYER, (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u ? 2u : 8u);
    draw_on_screen(g);
    step_anim(g);
}
