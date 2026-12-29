#include "helpers.h"

#define CAMERA_PAGE 0x1E58u
#define CAMERA_DRAWN (CAMERA_PAGE + OBJ_ACTIVE)
#define CAMERA_STATE (CAMERA_PAGE + OBJ_STATE)
#define CAMERA_BOUND_STEP (CAMERA_PAGE + 0x0Au)
#define CAMERA_TOP_SPEED (CAMERA_PAGE + 0x0Cu)
#define CAMERA_BACK_SPEED (CAMERA_PAGE + 0x1Au)
#define SHAKE_X 0x01u
#define SHAKE_Y 0x02u
#define SHAKE_TIME 0x31u
#define SHAKE_PERIOD 0x36u
#define SHAKE_COUNT 0x38u
#define SHAKE_SIZE 0x3Au
#define SHAKE_SIDE 0x3Cu
#define NEAR_EDGE 4u
#define BACK_PAGE 0x1E98u
#define BACK_DRAWN (BACK_PAGE + OBJ_ACTIVE)
#define BACK_STATE WRAM_BACK_LAYER_STATE
#define BACK_STEP (BACK_PAGE + OBJ_SUB_STATE)
#define BACK_NEXT_STATE (BACK_PAGE + OBJ_STEP)
#define BACK_OFFSET_X (BACK_PAGE + 0x0Au)
#define BACK_OFFSET_Y (BACK_PAGE + 0x0Cu)
#define BACK_REDRAW_X (BACK_PAGE + 0x0Eu)
#define BACK_REDRAW_Y (BACK_PAGE + 0x10u)
#define BACK_KEEP_LAST (BACK_PAGE + 0x12u)
#define BACK_PROGRESS (BACK_PAGE + 0x1Cu)
#define BACK_TOP_SPEED 0x10u
#define SCREEN_SIZE 0x100u

enum {
    BACK_START = 0x00,
    BACK_HALF_SPEED = 0x02,
    BACK_LOCKED = 0x04,
    BACK_SCROLL_IN = 0x06,
    BACK_REDRAW = 0x08,
    BACK_FREE = 0x0A,
    BACK_IDLE = 0x0C,
    BACK_HALF_X = 0x0E,
    BACK_HALF_Y = 0x10
};

typedef struct {
    uint32_t player;
    uint32_t player_last;
    uint32_t place;
    uint32_t target_min;
    uint32_t min;
    uint32_t first_edge;
    uint32_t target_max;
    uint32_t max;
    uint32_t last_edge;
} CameraAxis;

static const CameraAxis ACROSS = {
    WRAM_PLAYER_X, WRAM_PLAYER_LAST_X, WRAM_CAMERA_X,
    WRAM_CAMERA_TARGET_MIN_X, WRAM_CAMERA_MIN_X, WRAM_CAMERA_WINDOW_LEFT,
    WRAM_CAMERA_TARGET_MAX_X, WRAM_CAMERA_MAX_X, WRAM_CAMERA_WINDOW_RIGHT
};

static const CameraAxis DOWN = {
    WRAM_PLAYER_Y, WRAM_PLAYER_LAST_Y, WRAM_CAMERA_Y,
    WRAM_CAMERA_TARGET_MIN_Y, WRAM_CAMERA_MIN_Y, WRAM_CAMERA_WINDOW_TOP,
    WRAM_CAMERA_TARGET_MAX_Y, WRAM_CAMERA_MAX_Y, WRAM_CAMERA_WINDOW_BOTTOM
};

static bool is_less(uint16_t a, uint16_t b) {
    return (uint16_t)(a - b) >= 0x8000u;
}

ROUTINE(update_camera) {
    uint16_t page = g->dp;
    g->dp = CAMERA_PAGE;
    switch (ram8(g, CAMERA_STATE)) {
    case 0u: camera_start(g); break;
    case 2u: camera_follow(g); break;
    case 4u: camera_hold(g); break;
    default: break;
    }
    if ((ram8(g, WRAM_CAMERA_SHAKE) & SHAKE_X) != 0u) {
        shake_camera_x(g);
    }
    if ((ram8(g, WRAM_CAMERA_SHAKE) & SHAKE_Y) != 0u) {
        shake_camera_y(g);
    }
    ease_camera_bounds(g);
    if (ram8(g, CAMERA_DRAWN) != 0u) {
        draw_front_edges(g);
    }
    set_ram16(g, WRAM_BG1_X, ram16(g, WRAM_CAMERA_X));
    set_ram16(g, WRAM_BG1_Y, ram16(g, WRAM_CAMERA_Y));
    g->dp = page;
}

static void keep_last_camera(Game *g) {
    set_ram16(g, WRAM_CAMERA_LAST_X, ram16(g, WRAM_CAMERA_X));
    set_ram16(g, WRAM_CAMERA_LAST_Y, ram16(g, WRAM_CAMERA_Y));
}

ROUTINE(camera_start) {
    keep_last_camera(g);
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_X, ram16(g, WRAM_CAMERA_MAX_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_X, ram16(g, WRAM_CAMERA_MIN_X));
    set_ram16(g, WRAM_CAMERA_TARGET_MAX_Y, ram16(g, WRAM_CAMERA_MAX_Y));
    set_ram16(g, WRAM_CAMERA_TARGET_MIN_Y, ram16(g, WRAM_CAMERA_MIN_Y));
    set_ram16(g, CAMERA_BOUND_STEP, 2u);
    set_ram16(g, CAMERA_TOP_SPEED, 8u);
    set_ram8(g, CAMERA_STATE, 2u);
}

ROUTINE(camera_hold) {
    (void)g;
}

ROUTINE(camera_follow) {
    set_obj16(g, OBJ_LAST_X, obj16(g, OBJ_X));
    set_obj16(g, OBJ_LAST_Y, obj16(g, OBJ_Y));
    set_obj16(g, OBJ_X_SPEED, 0u - obj16(g, OBJ_SPAWN_FLAG));
    camera_track_y(g);
    camera_track_x(g);
    camera_limit_x_speed(g);
    camera_limit_y_speed(g);
    if (((uint16_t)(obj16(g, OBJ_GROUP) - obj16(g, OBJ_X)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_X, obj16(g, OBJ_GROUP));
        set_ram16(g, 0u, obj16(g, OBJ_GROUP) + 0x0100u);
        if (((uint16_t)((ram16(g, WRAM_PLAYER_X) + 8u) - ram16(g, 0u)) & 0x8000u) == 0u) {
            set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_GROUP) + 0x00F8u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_VISIBLE) - obj16(g, OBJ_X)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_X, obj16(g, OBJ_VISIBLE));
        if (((uint16_t)((ram16(g, WRAM_PLAYER_X) - 8u) - obj16(g, OBJ_VISIBLE)) & 0x8000u) != 0u) {
            set_ram16(g, WRAM_PLAYER_X, obj16(g, OBJ_VISIBLE) + 8u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_ANIM_STEP) - obj16(g, OBJ_Y)) & 0x8000u) != 0u) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_ANIM_STEP));
        set_ram16(g, 0u, obj16(g, OBJ_ANIM_STEP) + 0x00E0u);
        if (((uint16_t)((ram16(g, WRAM_PLAYER_Y) - 0x0020u) - ram16(g, 0u)) & 0x8000u) != 0u || (ram8(g, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
            return;
        }
        set_ram8(g, WRAM_PLAYER_DAMAGE, 0x7Fu);
        damage_player_knockback_alias(g);
    }
    if (((uint16_t)(obj16(g, OBJ_LAYER) - obj16(g, OBJ_Y)) & 0x8000u) == 0u) {
        set_obj16(g, OBJ_Y, obj16(g, OBJ_LAYER));
    }
}

static void limit_camera_speed(Game *g, uint32_t place, uint32_t last) {
    uint16_t before = ram16(g, last);
    uint16_t moved = (uint16_t)(ram16(g, place) - before);
    uint16_t top = ram16(g, CAMERA_TOP_SPEED);
    uint16_t back = ram16(g, CAMERA_BACK_SPEED);
    if (moved < 0x8000u) {
        moved = is_less(moved, top) ? moved : top;
    } else {
        moved = is_less(moved, back) ? back : moved;
    }
    set_ram16(g, place, (uint16_t)(before + moved));
}

ROUTINE(camera_limit_y_speed) {
    limit_camera_speed(g, WRAM_CAMERA_Y, WRAM_CAMERA_LAST_Y);
}

ROUTINE(camera_limit_x_speed) {
    limit_camera_speed(g, WRAM_CAMERA_X, WRAM_CAMERA_LAST_X);
}

static void track_player(Game *g, uint32_t player, uint32_t place, uint32_t first_edge, uint32_t last_edge) {
    uint16_t on_screen = (uint16_t)(ram16(g, player) - ram16(g, place));
    int16_t before_first = (int16_t)(uint16_t)(on_screen - ram16(g, first_edge));
    int16_t after_last = (int16_t)(uint16_t)(on_screen - ram16(g, last_edge));
    if (before_first < 0) {
        add_ram16(g, place, before_first);
    } else if (after_last > 0) {
        add_ram16(g, place, after_last);
    }
}

ROUTINE(camera_track_x) {
    track_player(g, WRAM_PLAYER_X, WRAM_CAMERA_X, WRAM_CAMERA_WINDOW_LEFT, WRAM_CAMERA_WINDOW_RIGHT);
}

ROUTINE(camera_track_y) {
    track_player(g, WRAM_PLAYER_Y, WRAM_CAMERA_Y, WRAM_CAMERA_WINDOW_TOP, WRAM_CAMERA_WINDOW_BOTTOM);
}

static void run_back_layer(Game *g, uint8_t state) {
    switch (state) {
    case BACK_START: back_layer_start(g); break;
    case BACK_HALF_SPEED: back_layer_half_speed(g); break;
    case BACK_LOCKED: back_layer_locked(g); break;
    case BACK_SCROLL_IN: back_layer_scroll_in(g); break;
    case BACK_REDRAW: back_layer_redraw_step(g); break;
    case BACK_FREE: back_layer_free(g); break;
    case BACK_IDLE: back_layer_idle(g); break;
    case BACK_HALF_X: back_layer_half_x(g); break;
    case BACK_HALF_Y: back_layer_half_y(g); break;
    default: break;
    }
}

static void keep_last_back_layer(Game *g) {
    set_ram16(g, WRAM_BACK_LAYER_LAST_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, WRAM_BACK_LAYER_LAST_Y, ram16(g, WRAM_BACK_LAYER_Y));
}

ROUTINE(update_back_layer) {
    uint16_t page = g->dp;
    g->dp = BACK_PAGE;
    if (ram8(g, BACK_KEEP_LAST) == 0u) {
        keep_last_back_layer(g);
    }
    run_back_layer(g, ram8(g, BACK_STATE));
    if (ram8(g, BACK_DRAWN) != 0u) {
        draw_back_edges(g);
    }
    set_ram16(g, WRAM_BG2_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, WRAM_BG2_Y, ram16(g, WRAM_BACK_LAYER_Y));
    g->dp = page;
}

ROUTINE(back_layer_start) {
    set_ram8(g, BACK_STATE, BACK_HALF_SPEED);
}

ROUTINE(back_layer_idle) {
    (void)g;
}

ROUTINE(back_layer_half_speed) {
    back_layer_y_half(g);
    back_layer_x_half(g);
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) - 0x0010u);
            } else {
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) + 0x0010u);
        } else {
            set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0100u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) - 0x0010u);
            } else {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) + 0x0010u);
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0100u);
        }
    }
}

ROUTINE(back_layer_locked) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + obj16(g, OBJ_TYPE));
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + obj16(g, OBJ_SPAWN_FLAG));
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) - 0x0010u);
            } else {
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) + 0x0010u);
        } else {
            set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0100u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) - 0x0010u);
            } else {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) + 0x0010u);
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0100u);
        }
    }
}

ROUTINE(back_layer_half_x) {
    back_layer_x_half(g);
    set_obj16(g, OBJ_Y, ram16(g, WRAM_CAMERA_Y) + obj16(g, OBJ_SPAWN_FLAG));
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) - 0x0010u);
            } else {
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) + 0x0010u);
        } else {
            set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0100u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) - 0x0010u);
            } else {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) + 0x0010u);
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0100u);
        }
    }
}

ROUTINE(back_layer_half_y) {
    set_obj16(g, OBJ_X, ram16(g, WRAM_CAMERA_X) + obj16(g, OBJ_TYPE));
    back_layer_y_half(g);
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) - 0x0010u);
            } else {
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) + 0x0010u);
        } else {
            set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0100u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) - 0x0010u);
            } else {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) + 0x0010u);
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0100u);
        }
    }
}

ROUTINE(back_layer_fixed_point) {
    set_ram16(g, WRAM_BACK_LAYER_X, obj16(g, OBJ_VISIBLE));
    set_ram16(g, WRAM_BACK_LAYER_Y, obj16(g, OBJ_GROUP));
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) - 0x0010u);
            } else {
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) + 0x0010u);
        } else {
            set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0100u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) - 0x0010u);
            } else {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) + 0x0010u);
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0100u);
        }
    }
}

ROUTINE(back_layer_half_x_fixed_y) {
    set_ram16(g, WRAM_BACK_LAYER_Y, 0x0100u);
    back_layer_x_half(g);
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) - 0x0010u);
            } else {
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) + 0x0010u);
        } else {
            set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0100u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) - 0x0010u);
            } else {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) + 0x0010u);
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0100u);
        }
    }
}

ROUTINE(back_layer_scroll_in) {
    switch (ram8(g, BACK_STEP)) {
    case 0u: back_layer_scroll_in_start(g); break;
    case 2u: back_layer_scroll_in_step(g); break;
    default: break;
    }
}

ROUTINE(back_layer_scroll_in_start) {
    set_ram16(g, BACK_PROGRESS, ram16(g, WRAM_BACK_LAYER_Y));
    add_ram16(g, WRAM_BACK_LAYER_Y, SCREEN_SIZE);
    set_ram8(g, BACK_STEP, 2u);
}

static void go_to_next_state(Game *g) {
    set_ram8(g, BACK_STATE, ram8(g, BACK_NEXT_STATE));
    set_ram8(g, BACK_STEP, 0u);
    set_ram8(g, BACK_NEXT_STATE, 0u);
}

ROUTINE(back_layer_scroll_in_step) {
    add_ram16(g, WRAM_BACK_LAYER_Y, -(int)BACK_TOP_SPEED);
    if (ram16(g, WRAM_BACK_LAYER_Y) == ram16(g, BACK_PROGRESS)) {
        go_to_next_state(g);
        set_ram16(g, WRAM_BACK_LAYER_BUSY, 0u);
    }
}

ROUTINE(back_layer_hold) {
    set_ram8(g, BACK_STATE, BACK_IDLE);
    set_ram8(g, BACK_KEEP_LAST, BACK_IDLE);
    set_ram8(g, BACK_DRAWN, 0u);
}

ROUTINE(back_layer_start_scroll_in_long) {
    back_layer_start_scroll_in(g);
}

ROUTINE(back_layer_start_scroll_in) {
    uint8_t state = ram8(g, BACK_STATE);
    if (state != BACK_SCROLL_IN) {
        set_ram8(g, BACK_NEXT_STATE, state);
    }
    set_ram8(g, BACK_STATE, BACK_SCROLL_IN);
    set_ram8(g, BACK_STEP, 0u);
    set_ram8(g, WRAM_BACK_LAYER_BUSY, BACK_SCROLL_IN);
}

ROUTINE(back_layer_redraw_step) {
    switch (ram8(g, BACK_STEP)) {
    case 0u: back_layer_redraw_start(g); break;
    case 2u: back_layer_redraw_row(g); break;
    default: break;
    }
}

ROUTINE(back_layer_redraw_start) {
    set_ram16(g, BACK_PROGRESS, 0u);
    set_ram16(g, BACK_REDRAW_X, ram16(g, WRAM_BACK_LAYER_X));
    set_ram16(g, BACK_REDRAW_Y, ram16(g, WRAM_BACK_LAYER_Y));
    set_ram8(g, BACK_STEP, 2u);
}

ROUTINE(back_layer_redraw_row) {
    set_ram16(g, 0u, obj16(g, OBJ_VISIBLE));
    set_ram16(g, 2u, obj16(g, OBJ_GROUP) + obj16(g, OBJ_Y_SPEED));
    draw_back_row(g);
    switch (obj8(g, OBJ_STEP)) {
    case 0u: back_layer_start(g); break;
    case 2u: back_layer_half_speed(g); break;
    case 4u: back_layer_locked(g); break;
    case 6u: back_layer_scroll_in(g); break;
    case 8u: back_layer_redraw_step(g); break;
    case 0x0Au: back_layer_free(g); break;
    case 0x0Cu: back_layer_idle(g); break;
    case 0x0Eu: back_layer_half_x(g); break;
    case 0x10u: back_layer_half_y(g); break;
    case 0x12u: back_layer_fixed_point(g); break;
    case 0x14u: back_layer_half_x_fixed_y(g); break;
    default: break;
    }
    uint16_t y_speed = obj16(g, OBJ_Y_SPEED);
    set_obj16(g, OBJ_Y_SPEED, y_speed + 0x0010u);
    if (((uint16_t)(y_speed - 0x00F0u) & 0x8000u) == 0u) {
        set_obj8(g, OBJ_STATE, obj8(g, OBJ_STEP));
        set_obj16(g, OBJ_SUB_STATE, 0u);
    }
}

ROUTINE(back_layer_free) {
    if (((uint16_t)(obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) & 0x8000u) != 0u) {
        uint16_t value = 0u - (obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X));
        if ((int16_t)(value - 0x0010u) >= 0) {
            if ((int16_t)(value - 0x0108u) < 0) {
                set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) - 0x0010u);
            } else {
                set_obj16(g, OBJ_X, obj16(g, OBJ_X) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_X) - obj16(g, OBJ_LAST_X)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_X, obj16(g, OBJ_LAST_X) + 0x0010u);
        } else {
            set_obj16(g, OBJ_X, obj16(g, OBJ_X) - 0x0100u);
        }
    }
    if (((uint16_t)(obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) & 0x8000u) != 0u) {
        uint16_t value_2 = 0u - (obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y));
        if ((int16_t)(value_2 - 0x0010u) >= 0) {
            if ((int16_t)(value_2 - 0x0108u) < 0) {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) - 0x0010u);
            } else {
                set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) + 0x0100u);
            }
        }
    } else if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0010u) >= 0) {
        if ((int16_t)((obj16(g, OBJ_Y) - obj16(g, OBJ_LAST_Y)) - 0x0108u) < 0) {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_LAST_Y) + 0x0010u);
        } else {
            set_obj16(g, OBJ_Y, obj16(g, OBJ_Y) - 0x0100u);
        }
    }
}

ROUTINE(back_layer_x_half) {
    set_ram16(g, WRAM_BACK_LAYER_X, (uint16_t)((ram16(g, WRAM_CAMERA_X) >> 1) + ram16(g, BACK_OFFSET_X)));
}

ROUTINE(back_layer_y_half) {
    set_ram16(g, WRAM_BACK_LAYER_Y, (uint16_t)((ram16(g, WRAM_CAMERA_Y) >> 1) + ram16(g, BACK_OFFSET_Y)));
}

static void shake_camera(Game *g, uint32_t axis, uint32_t place, uint8_t flag) {
    add_obj8(g, SHAKE_TIME + axis, -1);
    if (obj8(g, SHAKE_TIME + axis) == 0u) {
        set_ram8(g, WRAM_CAMERA_SHAKE, ram8(g, WRAM_CAMERA_SHAKE) & (uint8_t)~flag);
        return;
    }
    add_obj8(g, SHAKE_COUNT + axis, -1);
    if (obj8(g, SHAKE_COUNT + axis) == 0u) {
        set_obj8(g, SHAKE_SIDE + axis, obj8(g, SHAKE_SIDE + axis) ^ 0x80u);
        set_obj8(g, SHAKE_COUNT + axis, obj8(g, SHAKE_PERIOD + axis));
    }
    if (obj8(g, SHAKE_SIDE + axis) < 0x80u) {
        add_ram16(g, place, obj8(g, SHAKE_SIZE + axis));
    }
}

ROUTINE(shake_camera_x) {
    shake_camera(g, 0u, WRAM_CAMERA_X, SHAKE_X);
}

ROUTINE(shake_camera_y) {
    shake_camera(g, 1u, WRAM_CAMERA_Y, SHAKE_Y);
}

static bool is_player_at_edge(const Game *g, const CameraAxis *axis, uint32_t edge_place) {
    uint16_t on_screen = (uint16_t)(ram16(g, axis->player) - ram16(g, axis->place));
    uint16_t edge = ram16(g, edge_place);
    return (uint16_t)(on_screen - edge + 2u + (on_screen >= edge ? 1u : 0u)) < NEAR_EDGE;
}

static uint16_t player_moved(const Game *g, const CameraAxis *axis) {
    return (uint16_t)(ram16(g, axis->player) - ram16(g, axis->player_last));
}

static void ease_min(Game *g, const CameraAxis *axis) {
    uint16_t target = ram16(g, axis->target_min);
    uint16_t place = ram16(g, axis->place);
    uint16_t step = ram16(g, CAMERA_BOUND_STEP);
    uint16_t bound = target;
    if (target == ram16(g, axis->min)) {
        return;
    }
    if (!is_less(target, place)) {
        uint16_t eased = (uint16_t)(place + step);
        bound = is_less(eased, target) ? eased : target;
    } else if (!is_player_at_edge(g, axis, axis->first_edge)) {
        uint16_t moved = player_moved(g, axis);
        uint16_t eased = (uint16_t)((moved < 0x8000u ? 0u : moved) + place - step);
        bound = is_less(eased, target) ? target : eased;
    }
    set_ram16(g, axis->min, bound);
}

static void ease_max(Game *g, const CameraAxis *axis) {
    uint16_t target = ram16(g, axis->target_max);
    uint16_t place = ram16(g, axis->place);
    uint16_t step = ram16(g, CAMERA_BOUND_STEP);
    uint16_t bound = target;
    if (target == ram16(g, axis->max)) {
        return;
    }
    if (is_less(target, place)) {
        uint16_t eased = (uint16_t)(place - step);
        bound = is_less(eased, target) ? target : eased;
    } else if (!is_player_at_edge(g, axis, axis->last_edge)) {
        uint16_t moved = player_moved(g, axis);
        uint16_t eased = (uint16_t)((moved < 0x8000u ? moved : 0u) + place + step);
        bound = is_less(eased, target) ? eased : target;
    }
    set_ram16(g, axis->max, bound);
}

ROUTINE(ease_camera_bounds) {
    ease_min(g, &ACROSS);
    ease_max(g, &ACROSS);
    ease_min(g, &DOWN);
    ease_max(g, &DOWN);
}
