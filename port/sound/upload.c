#include "common.h"

enum {
    IDLE,
    WAIT_FOR_SENDER,
    WAIT_FOR_FIRST_BYTE,
    WAIT_FOR_NEXT_BYTE
};

enum {
    LISTENING_LOW = 0xAA,
    LISTENING_HIGH = 0xBB,
    SENDER_READY = 0xCC
};

static void answer(Sound *s, uint8_t port, uint8_t value) {
    s->answer(s->owner, port, value);
}

void driver_begin_upload(Sound *s) {
    driver_stop_all(s);
    answer(s, 0u, LISTENING_LOW);
    answer(s, 1u, LISTENING_HIGH);
    s->receiving = WAIT_FOR_SENDER;
}

static void begin_block(Sound *s) {
    s->target = (uint16_t)(s->in[2] | s->in[3] << 8);
    if (s->in[1] != 0u) {
        answer(s, 0u, s->in[0]);
        s->receiving = WAIT_FOR_FIRST_BYTE;
        return;
    }
    answer(s, 2u, 0u);
    set(s, COMMANDS_DONE, 1u);
    set(s, TICKS_WAITING, 0u);
    answer(s, 0u, s->in[0]);
    s->receiving = IDLE;
}

static void take_byte(Sound *s) {
    set(s, (uint16_t)(s->target + s->counter), s->in[1]);
    answer(s, 0u, s->counter);
    s->receiving = WAIT_FOR_NEXT_BYTE;
}

static void take_next(Sound *s) {
    if (s->in[0] == s->counter) {
        return;
    }
    s->counter++;
    if (s->counter == 0u) {
        s->target = (uint16_t)(s->target + 0x100u);
    }
    if (s->in[0] == s->counter) {
        take_byte(s);
    } else {
        begin_block(s);
    }
}

bool driver_is_receiving(const Sound *s) {
    return s->receiving != IDLE;
}

void driver_receive(Sound *s) {
    if (s->receiving == WAIT_FOR_SENDER && s->in[0] == SENDER_READY) {
        begin_block(s);
    } else if (s->receiving == WAIT_FOR_NEXT_BYTE) {
        take_next(s);
    }
    if (s->receiving == WAIT_FOR_FIRST_BYTE && s->in[0] == 0u) {
        s->counter = 0u;
        take_byte(s);
    }
}
