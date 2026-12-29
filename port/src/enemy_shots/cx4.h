#ifndef MMX3_ENEMY_SHOTS_CX4_H
#define MMX3_ENEMY_SHOTS_CX4_H
#define CX4_X 0x7F80u
#define CX4_X_HIGH 0x7F82u
#define CX4_Y 0x7F83u
#define CX4_Y_HIGH 0x7F85u
#define CX4_SPEED 0x7F86u
#define CX4_SPEED_HIGH 0x7F88u
#define CX4_X_SPEED 0x7F89u
#define CX4_Y_SPEED 0x7F8Cu

static inline void call_cx4(Game *g, uint8_t function) {
    set_a8(g, 2u);
    g->y = function;
    cx4_run(g);
}

#endif
