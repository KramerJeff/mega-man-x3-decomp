#include "game.h"
#include "play.h"

#define CURRENT_TASK 0xA0u
#define SLOTS 0x30u
#define SLOT_BYTES 0x10u
#define BACKGROUND 0x60u
#define LOOP_COUNT 0x09CBu

enum { FREE, READY, WAITING, RUNNING };

static void start(Game *g, uint8_t slot) {
    set_obj8(g, CURRENT_TASK, slot);
    set_obj8(g, SLOTS + slot, RUNNING);
    c_side_start_task(g->host, slot, ram16(g, SLOTS + 2u + slot));
}

static void resume(Game *g, uint8_t slot) {
    set_obj8(g, CURRENT_TASK, slot);
    set_obj8(g, SLOTS + slot, RUNNING);
    c_side_resume_task(g->host, slot);
}

static void run_slots(Game *g) {
    CSide *side = g->host;
    for (uint8_t slot = 0u; slot < BACKGROUND; slot = (uint8_t)(slot + SLOT_BYTES)) {
        uint8_t state = obj8(g, SLOTS + slot);
        side->late = false;
        if (state == READY) {
            start(g, slot);
        } else if (state == WAITING) {
            uint8_t left = (uint8_t)(obj8(g, SLOTS + 1u + slot) - 1u);
            set_obj8(g, SLOTS + 1u + slot, left);
            if (left == 0u) {
                resume(g, slot);
            }
        }
        if (side->late) {
            return;
        }
    }
    set_ram8(g, FRAME_FLAG, 0u);
    uint8_t state = obj8(g, SLOTS + BACKGROUND);
    if (state == READY) {
        start(g, BACKGROUND);
    } else if (state > READY) {
        resume(g, BACKGROUND);
    }
}

ROUTINE(scheduler) {
    for (;;) {
        while (ram8(g, FRAME_FLAG) == 0u) {
            c_side_wait_frame(g->host);
        }
        set_ram8(g, LOOP_COUNT, (uint8_t)(ram8(g, LOOP_COUNT) + 1u));
        run_slots(g);
    }
}

static void pause(Game *g, uint8_t frames) {
    Game kept = *g;
    uint8_t slot = obj8(g, CURRENT_TASK);
    set_obj8(g, SLOTS + slot, WAITING);
    set_obj8(g, SLOTS + 1u + slot, frames);
    c_side_pause_task(g->host);
    kept.a = g->a;
    kept.db = g->db;
    kept.dp = g->dp;
    *g = kept;
}

ROUTINE(task_yield) {
    pause(g, 1u);
}

ROUTINE(task_wait) {
    pause(g, (uint8_t)g->a);
}

ROUTINE(task_wait_long) {
    task_wait(g);
}

ROUTINE(task_yield_if_late) {
    c_side_check_late(g->host);
    uint8_t flag = ram8(g, FRAME_FLAG);
    g->n = (flag & 0x80u) != 0u;
    g->v = (flag & 0x40u) != 0u;
    g->z = ((uint8_t)g->a & flag) == 0u;
    if (g->n) {
        ((CSide *)g->host)->late = true;
        pause(g, 1u);
    }
}

ROUTINE(task_end) {
    set_obj8(g, SLOTS + obj8(g, CURRENT_TASK), FREE);
    for (;;) {
        c_side_pause_task(g->host);
    }
}

ROUTINE(crash_loop) {
    CSide *side = g->host;
    say(side->message, "the C game reached crash_loop;");
    side->failed = true;
    for (;;) {
        c_side_wait_frame(side);
    }
}
