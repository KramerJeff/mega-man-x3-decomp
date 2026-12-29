#include "helpers.h"

#define PART_ANIMATIONS SET_PART_ANIM_DATA
#define SCRIPT_BANK (SET_ANIM_DATA & 0xFF0000u)
#define PART_ANIM_BANK (PART_ANIMATIONS & 0xFF0000u)
#define NEW_FRAME 0x80u
#define LOOPS_AFTER 0x80u
#define KEEP_FRAME 0xFFu

static void read_step(Game *g, uint32_t bank, uint16_t step) {
    set_obj16(g, OBJ_ANIM_STEP, step);
    set_obj8(g, OBJ_ANIM_TIMER, mem8(g, bank | step));
    set_obj8(g, OBJ_FRAME_FLAGS, mem8(g, (bank | step) + 1u));
    set_obj8(g, OBJ_FRAME, (uint8_t)(mem8(g, (bank | step) + 2u) | NEW_FRAME));
    g->a = (uint16_t)((step & 0xFF00u) | NEW_FRAME);
    g->y = 2u;
}

ROUTINE(step_anim) {
    uint8_t timer = (uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u);
    set_obj8(g, OBJ_ANIM_TIMER, timer);
    g->x &= 0xFFu;
    g->y &= 0xFFu;
    if (timer != 0u) {
        return;
    }
    uint32_t sum = (uint32_t)obj16(g, OBJ_ANIM_STEP) + 3u;
    uint16_t step = (uint16_t)sum;
    if (obj8(g, OBJ_FRAME_FLAGS) & LOOPS_AFTER) {
        set_obj16(g, OBJ_ANIM_STEP, step);
        step = (uint16_t)(step + mem16(g, SCRIPT_BANK | step) + (sum >> 16));
    }
    read_step(g, SCRIPT_BANK, step);
}

ROUTINE(set_anim) {
    uint16_t number = (uint16_t)(g->a & 0xFFu);
    set_ram16(g, 0x0Eu, g->a);
    set_ram16(g, 0x0Cu, obj8(g, OBJ_SPRITE_SET));
    uint32_t entry = obj8(g, OBJ_SPRITE_SET) * 3u;
    uint16_t scripts = rom16(g, SET_ANIM_DATA + entry);
    uint32_t bank = (uint32_t)rom8(g, SET_ANIM_DATA + entry + 2u) << 16;
    set_obj16(g, OBJ_ANIM_STEP, scripts);
    read_step(g, bank, (uint16_t)(mem16(g, bank + scripts + number * 2u) + scripts));
    g->x = (uint16_t)(entry & 0xFFu);
}

static void place_part_frames(Game *g) {
    uint16_t step = obj16(g, OBJ_ANIM_STEP);
    set_obj8(g, OBJ_ANIM_TIMER, mem8(g, PART_ANIM_BANK | step));
    uint16_t count = mem8(g, (PART_ANIM_BANK | step) + 1u);
    set_obj8(g, OBJ_ANIM_FLAGS, mem8(g, (PART_ANIM_BANK | step) + 2u));
    step = (uint16_t)(step + 3u);
    set_ram16(g, 0u, count);
    uint16_t index = ram16(g, 0x0Cu);
    do {
        uint16_t part = ram16(g, WRAM_PART_LIST + index);
        uint32_t record = PART_ANIM_BANK | step;
        set_ram8(g, (uint16_t)(part + OBJ_ANIM_FLAGS), obj8(g, OBJ_ANIM_FLAGS));
        set_ram8(g, (uint16_t)(part + OBJ_GROUP), mem8(g, record));
        uint8_t frame = mem8(g, record + 1u);
        if (frame != KEEP_FRAME) {
            set_ram8(g, (uint16_t)(part + OBJ_FRAME), frame);
        }
        set_ram8(g, (uint16_t)(part + OBJ_LAYER), (uint8_t)(mem8(g, record + 2u) + obj8(g, OBJ_LAYER)));
        set_ram8(g, (uint16_t)(part + OBJ_ATTR), mem8(g, record + 3u));
        step = (uint16_t)(step + 4u);
        set_ram16(g, (uint16_t)(part + OBJ_X_SPEED), mem16(g, PART_ANIM_BANK | step));
        step = (uint16_t)(step + 2u);
        set_ram16(g, (uint16_t)(part + OBJ_Y_SPEED), mem16(g, PART_ANIM_BANK | step));
        step = (uint16_t)(step + 2u);
        index = (uint16_t)(index + 2u);
        set_ram16(g, 0x0Cu, index);
        count--;
        set_ram16(g, 0u, count);
    } while (count != 0u);
    set_obj16(g, OBJ_ANIM_STEP, step);
}

ROUTINE(step_part_anim) {
    uint8_t timer = (uint8_t)(obj8(g, OBJ_ANIM_TIMER) - 1u);
    set_obj8(g, OBJ_ANIM_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    set_ram16(g, 0x0Cu, obj8(g, OBJ_GROUP));
    uint16_t step = obj16(g, OBJ_ANIM_STEP);
    if (mem8(g, PART_ANIM_BANK | step) == 0u) {
        step = (uint16_t)(step + 2u);
        set_obj16(g, OBJ_ANIM_STEP, step);
        uint16_t jump = mem16(g, PART_ANIM_BANK | step);
        if (jump == 0u) {
            return;
        }
        set_obj16(g, OBJ_ANIM_STEP, (uint16_t)(step + jump));
    }
    place_part_frames(g);
}

ROUTINE(set_part_anim) {
    uint16_t number = (uint16_t)(g->a & 0xFFu);
    set_ram16(g, 0x0Eu, g->a);
    set_ram16(g, 0x0Cu, obj8(g, OBJ_GROUP));
    uint16_t scripts = rom16(g, PART_ANIMATIONS + obj8(g, OBJ_SPRITE_SET) * 2u);
    set_obj16(g, OBJ_ANIM_STEP, scripts);
    set_obj16(g, OBJ_ANIM_STEP, (uint16_t)(mem16(g, PART_ANIM_BANK + scripts + number * 2u) + scripts));
    place_part_frames(g);
}
