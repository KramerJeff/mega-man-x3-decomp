#include "helpers.h"

static bool is_within(Game *g, uint16_t margin_x, uint16_t width, uint16_t margin_y, uint16_t height) {
    g->a = (uint16_t)(obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X) + margin_x);
    g->c = g->a >= width;
    if (!g->c) {
        g->a = (uint16_t)(obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y) + margin_y);
        g->c = g->a >= height;
    }
    return !g->c;
}

ROUTINE(check_far_off_screen) {
    is_within(g, 0x40u, 0x180u, 0x40u, 0x160u);
}

ROUTINE(check_off_screen_by_margin) {
    set_ram16(g, 0u, (uint8_t)g->a);
    set_ram16(g, 2u, ((uint8_t)g->a << 1) + 0x0100u);
}

ROUTINE(draw_within_margin) {
    set_ram16(g, 0u, (uint8_t)g->a);
    set_ram16(g, 2u, ((uint8_t)g->a << 1) + 0x00E0u);
    set_ram16(g, 4u, ((uint8_t)g->a << 1) + 0x0100u);
    if ((uint16_t)((obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + ram16(g, 0u)) < ram16(g, 4u) && (uint16_t)((obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) + ram16(g, 0u)) < ram16(g, 4u)) {
        add_to_draw_list(g);
        return;
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
}

ROUTINE(draw_near_screen) {
    uint16_t value_3 = (obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + 0x0060u;
    uint16_t value = 0u;
    if (value_3 >= 0x01C0u) {
        value = value_3;
    } else {
        uint16_t value_2 = (obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) + 0x0050u;
        if (value_2 < 0x0180u) {
            g->a = value_2;
            add_to_draw_list(g);
            return;
        }
        value = value_2;
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
    g->a = value;
}

ROUTINE(draw_on_screen) {
    uint16_t value_3 = (obj16(g, OBJ_X) - ram16(g, WRAM_CAMERA_X)) + 0x0020u;
    bool flag = false;
    uint16_t value = 0u;
    if (value_3 >= 0x0140u) {
        value = value_3;
        flag = value_3 >= 0x0140u;
    } else {
        uint16_t value_2 = (obj16(g, OBJ_Y) - ram16(g, WRAM_CAMERA_Y)) + 0x0020u;
        if (value_2 < 0x0120u) {
            g->a = value_2;
            g->c = value_2 >= 0x0120u;
            add_to_draw_list(g);
            return;
        }
        value = value_2;
        flag = value_2 >= 0x0120u;
    }
    set_obj8(g, OBJ_VISIBLE, 0u);
    g->a = value;
    g->c = flag;
}

ROUTINE(add_to_draw_list) {
    set_obj8(g, OBJ_VISIBLE, 0x81u);
    uint8_t index = 0u;
    if ((obj8(g, OBJ_LAYER) & 0x80u) == 0u) {
        index = obj8(g, OBJ_LAYER);
    } else {
        index = 0x0Au;
    }
    set_a8(g, 0x81u);
    g->x = index;
    g->y = (uint8_t)g->y;
    switch (index) {
    case 0u: add_to_list_1(g); break;
    case 2u: add_to_list_2(g); break;
    case 4u: add_to_list_3(g); break;
    case 6u: add_to_list_4(g); break;
    case 8u: add_to_list_5(g); break;
    case 0x0Au: add_to_list_0(g); break;
    case 0x0Cu: add_to_list_nothing(g); break;
    default: break;
    }
}

ROUTINE(add_to_list_0) {
    uint8_t draw_counts = ram8(g, WRAM_DRAW_COUNTS);
    if (draw_counts >= 0x20u) {
        set_a8(g, draw_counts);
        g->c = draw_counts >= 0x20u;
        add_to_list_nothing(g);
        return;
    }
    uint8_t value = draw_counts << 1;
    set_ram16(g, WRAM_DRAW_LIST_0 + value, g->dp);
    add_ram8(g, WRAM_DRAW_COUNTS, 1);
    g->a = g->dp;
    g->x = value;
    g->c = (draw_counts & 0x80u) != 0u;
    add_to_list_nothing(g);
}

ROUTINE(add_to_list_nothing) {
    (void)g;
}

ROUTINE(add_to_list_1) {
    uint8_t draw_counts = ram8(g, WRAM_DRAW_COUNTS + 1u);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (draw_counts >= 0x20u) {
        value = high_byte(g->a);
        value_2 = draw_counts;
        flag = draw_counts >= 0x20u;
        index = (uint8_t)g->x;
    } else {
        set_ram16(g, WRAM_DRAW_LIST_1 + (uint8_t)(draw_counts << 1), g->dp);
        add_ram8(g, WRAM_DRAW_COUNTS + 1u, 1);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
        flag = (draw_counts & 0x80u) != 0u;
        index = draw_counts << 1;
    }
    g->a = (value << 8) | value_2;
    g->x = index;
    g->c = flag;
}

ROUTINE(add_to_list_2) {
    uint8_t draw_counts = ram8(g, WRAM_DRAW_COUNTS + 2u);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (draw_counts >= 0x20u) {
        value = high_byte(g->a);
        value_2 = draw_counts;
        flag = draw_counts >= 0x20u;
        index = (uint8_t)g->x;
    } else {
        set_ram16(g, WRAM_DRAW_LIST_2 + (uint8_t)(draw_counts << 1), g->dp);
        add_ram8(g, WRAM_DRAW_COUNTS + 2u, 1);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
        flag = (draw_counts & 0x80u) != 0u;
        index = draw_counts << 1;
    }
    g->a = (value << 8) | value_2;
    g->x = index;
    g->c = flag;
}

ROUTINE(add_to_list_3) {
    uint8_t draw_counts = ram8(g, WRAM_DRAW_COUNTS + 3u);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (draw_counts >= 0x20u) {
        value = high_byte(g->a);
        value_2 = draw_counts;
        flag = draw_counts >= 0x20u;
        index = (uint8_t)g->x;
    } else {
        set_ram16(g, WRAM_DRAW_LIST_3 + (uint8_t)(draw_counts << 1), g->dp);
        add_ram8(g, WRAM_DRAW_COUNTS + 3u, 1);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
        flag = (draw_counts & 0x80u) != 0u;
        index = draw_counts << 1;
    }
    g->a = (value << 8) | value_2;
    g->x = index;
    g->c = flag;
}

ROUTINE(add_to_list_4) {
    uint8_t draw_counts = ram8(g, WRAM_DRAW_COUNTS + 4u);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (draw_counts >= 0x20u) {
        value = high_byte(g->a);
        value_2 = draw_counts;
        flag = draw_counts >= 0x20u;
        index = (uint8_t)g->x;
    } else {
        set_ram16(g, WRAM_DRAW_LIST_4 + (uint8_t)(draw_counts << 1), g->dp);
        add_ram8(g, WRAM_DRAW_COUNTS + 4u, 1);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
        flag = (draw_counts & 0x80u) != 0u;
        index = draw_counts << 1;
    }
    g->a = (value << 8) | value_2;
    g->x = index;
    g->c = flag;
}

ROUTINE(add_to_list_5) {
    uint8_t draw_counts = ram8(g, WRAM_DRAW_COUNTS + 5u);
    bool flag = false;
    uint8_t index = 0u;
    uint8_t value = 0u;
    uint8_t value_2 = 0u;
    if (draw_counts >= 0x20u) {
        value = high_byte(g->a);
        value_2 = draw_counts;
        flag = draw_counts >= 0x20u;
        index = (uint8_t)g->x;
    } else {
        set_ram16(g, WRAM_DRAW_LIST_5 + (uint8_t)(draw_counts << 1), g->dp);
        add_ram8(g, WRAM_DRAW_COUNTS + 5u, 1);
        value = high_byte(g->dp);
        value_2 = (uint8_t)g->dp;
        flag = (draw_counts & 0x80u) != 0u;
        index = draw_counts << 1;
    }
    g->a = (value << 8) | value_2;
    g->x = index;
    g->c = flag;
}

static void add_to_speed(Game *g, uint32_t speed, uint32_t accel) {
    set_obj16(g, speed, (uint16_t)(obj16(g, speed) + obj8(g, accel)));
}

static void take_from_speed(Game *g, uint32_t speed, uint32_t accel) {
    set_obj16(g, speed, (uint16_t)(obj16(g, speed) - obj8(g, accel)));
}

static uint32_t position(const Game *g, uint32_t fraction) {
    return obj8(g, fraction) | ((uint32_t)obj16(g, fraction + 1u) << 8);
}

static void set_position(Game *g, uint32_t fraction, uint32_t value) {
    set_obj8(g, fraction, (uint8_t)value);
    set_obj16(g, fraction + 1u, (uint16_t)(value >> 8));
}

static uint32_t signed_speed(const Game *g, uint32_t speed) {
    return (uint32_t)(int32_t)(int16_t)obj16(g, speed);
}

ROUTINE(move_object_x) {
    uint32_t before = position(g, OBJ_X_SUB);
    uint32_t speed = signed_speed(g, OBJ_X_SPEED) & 0xFFFFFFu;
    set_position(g, OBJ_X_SUB, before + speed);
    g->a = (uint16_t)(((before + speed) & 0xFF00u) | obj8(g, OBJ_X + 1u));
}

ROUTINE(move_object_y) {
    uint32_t before = position(g, OBJ_Y_SUB);
    uint32_t speed = signed_speed(g, OBJ_Y_SPEED) & 0xFFFFFFu;
    set_position(g, OBJ_Y_SUB, before - speed);
    g->a = (uint16_t)(((before - speed) & 0xFF00u) | obj8(g, OBJ_Y + 1u));
}

ROUTINE(move_object) {
    move_object_x(g);
    move_object_y(g);
    set_ram8(g, 0u, (obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) ? 0xFFu : 0u);
}

ROUTINE(move_brake_both) {
    take_from_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    take_from_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_brake_y_speed_x) {
    take_from_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    add_to_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_speed_y_brake_x) {
    add_to_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    take_from_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_speed_both) {
    add_to_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    add_to_speed(g, OBJ_X_SPEED, OBJ_X_ACCEL);
    move_object(g);
}

ROUTINE(move_fall) {
    take_from_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    move_object(g);
}

ROUTINE(move_rise) {
    add_to_speed(g, OBJ_Y_SPEED, OBJ_Y_ACCEL);
    move_object(g);
}

ROUTINE(move_brake_both_signed) {
    uint16_t value_2 = 0u;
    if ((obj8(g, OBJ_Y_ACCEL) & 0x80u) == 0u) {
        value_2 = obj8(g, OBJ_Y_ACCEL);
    } else {
        value_2 = obj8(g, OBJ_Y_ACCEL) | 0xFF00u;
    }
    set_obj16(g, OBJ_Y_SPEED, 0u - (value_2 - obj16(g, OBJ_Y_SPEED)));
    uint16_t value_3 = 0u;
    if ((obj8(g, OBJ_X_ACCEL) & 0x80u) == 0u) {
        value_3 = obj8(g, OBJ_X_ACCEL);
    } else {
        value_3 = obj8(g, OBJ_X_ACCEL) | 0xFF00u;
    }
    set_obj16(g, OBJ_X_SPEED, 0u - (value_3 - obj16(g, OBJ_X_SPEED)));
    uint16_t x_sub = obj16(g, OBJ_X_SUB);
    set_obj16(g, OBJ_X_SUB, x_sub + obj16(g, OBJ_X_SPEED));
    uint8_t value = 0u;
    if ((obj8(g, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
        value = 0u;
    } else {
        value = 0xFFu;
    }
    uint8_t value_4 = (value + obj8(g, OBJ_X + 1u)) + (((uint32_t)x_sub + obj16(g, OBJ_X_SPEED) > 0xFFFFu) ? 1u : 0u);
    set_obj8(g, OBJ_X + 1u, value_4);
    uint16_t y_sub = obj16(g, OBJ_Y_SUB);
    set_obj16(g, OBJ_Y_SUB, y_sub - obj16(g, OBJ_Y_SPEED));
    set_ram8(g, 0u, 0u);
    if ((obj8(g, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        add_ram8(g, 0u, -1);
    }
    uint8_t value_5 = (obj8(g, OBJ_Y + 1u) - ram8(g, 0u)) - ((y_sub < obj16(g, OBJ_Y_SPEED)) ? 1u : 0u);
    set_obj8(g, OBJ_Y + 1u, value_5);
    g->a = (high_byte(obj16(g, OBJ_Y_SUB)) << 8) | value_5;
}
