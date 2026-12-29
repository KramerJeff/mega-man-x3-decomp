#ifndef MMX3_GAME_COMMON_H
#define MMX3_GAME_COMMON_H

#include "../title/common.h"

#define PLAY_STATE WRAM_PLAY_MODE
#define PLAY_STEP WRAM_PLAY_STEP
#define PLAY_SUB_STEP WRAM_PLAY_SUB_STEP
#define PLAY_SUB_SUB_STEP WRAM_PLAY_SUB_SUB_STEP
#define TASK_SLOT_1 (WRAM_TASKS + 0x10u)
#define TASK_SLOT_2 (WRAM_TASKS + 0x20u)
#define SRAM_RANDOM_SEED 0x700006u

static inline void bump8(Game *g, uint32_t at, int amount) {
    set_ram8(g, at, (uint8_t)(ram8(g, at) + amount));
}

static inline void bump_obj8(Game *g, uint32_t field, int amount) {
    set_obj8(g, field, (uint8_t)(obj8(g, field) + amount));
}

static inline void with_page_kept(Game *g, void (*routine)(Game *)) {
    uint16_t page = g->dp;
    routine(g);
    g->dp = page;
}

static inline void place_player(Game *g) {
    uint16_t page = g->dp;
    g->dp = PLAYER_PAGE;
    place_player_at_checkpoint(g);
    g->dp = page;
}

static inline bool camera_arrived(Game *g) {
    uint16_t camera = (uint16_t)(ram16(g, WRAM_CAMERA_Y) + 0x20u);
    uint16_t target = obj16(g, SCENE_TIMER);
    set_ram16(g, WRAM_CAMERA_Y, camera);
    g->a = camera;
    if (camera == target || (uint16_t)(camera - target) >= 0x8000u) {
        spawn_on_scroll(g);
        return false;
    }
    set_ram16(g, WRAM_CAMERA_Y, target);
    set_ram16(g, WRAM_CAMERA_LAST_Y, target);
    g->a = target;
    return true;
}

static inline void start_camera_below(Game *g) {
    uint16_t camera = ram16(g, WRAM_CAMERA_Y);
    set_obj16(g, SCENE_TIMER, camera);
    set_ram16(g, WRAM_CAMERA_Y, (uint16_t)(camera - 0x100u));
    set_ram16(g, WRAM_CAMERA_LAST_Y, (uint16_t)(camera - 0x120u));
    g->a = (uint16_t)(camera - 0x120u);
}

static inline void set_camera_window(Game *g, uint16_t top, uint16_t bottom, uint16_t left, uint16_t right) {
    set_ram16(g, WRAM_CAMERA_WINDOW_TOP, top);
    set_ram16(g, WRAM_CAMERA_WINDOW_BOTTOM, bottom);
    set_ram16(g, WRAM_CAMERA_WINDOW_LEFT, left);
    set_ram16(g, WRAM_CAMERA_WINDOW_RIGHT, right);
    g->a = right;
}

#endif
