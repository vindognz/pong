#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

#define WIN_W 800
#define WIN_H 600

#define TRAIL_LEN 12

typedef struct {
    int left; // -1 = down, 0 = none, +1 = up
    int right;
} Input;

typedef struct {
    /* ball */
    float x, y, vx, vy;
    float speed;

    /* paddles */
    float left_y, right_y;
    float shake_l, shake_r;

    /* match */
    int score_l, score_r;
    int serve_dir;
    float serve_timer;
    int winner; // 0 = none, 1 = left, 2 = right
    bool paused;
    float blink;

    /* ball trail */
    float trail_x[TRAIL_LEN];
    float trail_y[TRAIL_LEN];
    int trail_count;
    float trail_timer;
} Game;

void game_init(Game *g);
void game_restart(Game *g);
void game_update(Game *g, float dt, Input in);
void game_render(const Game *g);

#endif