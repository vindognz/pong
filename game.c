#include "game.h"

#include "audio.h"
#include "gfx.h"
#include "particles.h"
#include "text.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PADDLE_W      20.0f
#define PADDLE_H      100.0f
#define PADDLE_SPEED  400.0f
#define PADDLE_MARGIN 30.0f
#define LEFT_X        PADDLE_MARGIN
#define RIGHT_X       (WIN_W - PADDLE_MARGIN)

#define BALL_SIZE       20.0f
#define BALL_SPEED      400.0f
#define BALL_SPEED_STEP 25.0f
#define BALL_SPEED_MAX  800.0f

#define MAX_BOUNCE_ANGLE 1.0f // radians. ~57deg

#define SHAKE_TIME 0.15f // seconds
#define SHAKE_AMP  3.0f  // pixels
#define SHAKE_FREQ 80.0f // radians per second of timer

#define TRAIL_INTERVAL 0.012f

#define BG_R 0.2f
#define BG_G 0.2f
#define BG_B 0.4f

#define WIN_SCORE 7

static int rects_overlap(float ax, float ay, float aw, float ah,
                         float bx, float by, float bw, float bh)
{
    return fabsf(ax - bx) < (aw + bw) / 2.0f && fabsf(ay - by) < (ah + bh) / 2.0f;
}

static void reset_ball(Game *g)
{
    g->x = WIN_W / 2.0f;
    g->y = WIN_H / 2.0f;
    g->vx = 0.0f;
    g->vy = 0.0f;
    g->speed = BALL_SPEED;
    g->serve_timer = 1.0f;
    g->trail_count = 0;
}

static void serve(Game *g)
{
    // random angle between -0.5 and 0.5 rad
    float angle = ((float) rand() / (float) RAND_MAX - 0.5f);
    g->vx = g->serve_dir * g->speed * cosf(angle);
    g->vy = g->speed * sinf(angle);
}

void game_init(Game *g)
{
    memset(g, 0, sizeof(*g));
    g->left_y = WIN_H / 2.0f;
    g->right_y = WIN_H / 2.0f;
    g->serve_dir = 1;
    reset_ball(g);
}

void game_restart(Game *g)
{
    g->score_l = 0;
    g->score_r = 0;
    g->winner = 0;
    g->serve_dir = 1;
    reset_ball(g);
}

/* dir: +1 for the left paddle (ball leaves going right), -1 for the right paddle */
static bool paddle_bounce(Game *g, float px, float py, int dir)
{
    if (g->vx * dir >= 0.0f ||
        !rects_overlap(g->x, g->y, BALL_SIZE, BALL_SIZE, px, py, PADDLE_W, PADDLE_H)) {
        return false;
    }

    g->speed = fminf(g->speed + BALL_SPEED_STEP, BALL_SPEED_MAX);
    float offset = (g->y - py) / ((PADDLE_H + BALL_SIZE) / 2.0f);
    float angle = offset * MAX_BOUNCE_ANGLE;
    g->vx = dir * g->speed * cosf(angle);
    g->vy = g->speed * sinf(angle);
    g->x = px + dir * (PADDLE_W + BALL_SIZE) / 2.0f;
    audio_play(SND_PADDLE);
    return true;
}

static void update_ball(Game *g, float dt)
{
    float half = BALL_SIZE / 2.0f;

    if (g->serve_timer > 0.0f && g->winner == 0) {
        g->serve_timer -= dt;
        if (g->serve_timer <= 0.0f) {
            serve(g);
        }
    }

    g->x += g->vx * dt;
    g->y += g->vy * dt;

    // top and bottom walls
    if (g->y - half < 0.0f) {
        g->y = half;
        g->vy = -g->vy;
        audio_play(SND_WALL);
    }
    if (g->y + half > WIN_H) {
        g->y = WIN_H - half;
        g->vy = -g->vy;
        audio_play(SND_WALL);
    }

    // ball left the court
    if (g->x + half < 0.0f || g->x - half > WIN_W) {
        bool left_out = g->x < 0.0f;

        if (left_out) {
            g->score_r++;
        } else {
            g->score_l++;
        }

        if (g->score_l >= WIN_SCORE) g->winner = 1;
        if (g->score_r >= WIN_SCORE) g->winner = 2;

        audio_play(SND_SCORE);
        particles_spawn_puff(left_out ? 0.0f : (float) WIN_W, g->y,
                             left_out ? 1.0f : -1.0f, BALL_SIZE);

        // serve towards the player that just lost the point
        g->serve_dir = left_out ? -1 : 1;
        reset_ball(g);
    }

    if (paddle_bounce(g, LEFT_X, g->left_y, +1)) {
        g->shake_l = SHAKE_TIME;
    }
    if (paddle_bounce(g, RIGHT_X, g->right_y, -1)) {
        g->shake_r = SHAKE_TIME;
    }
}

static void update_paddles(Game *g, float dt, Input in)
{
    g->left_y  += in.left  * PADDLE_SPEED * dt;
    g->right_y += in.right * PADDLE_SPEED * dt;

    // keep the paddles on screen
    float min_y = PADDLE_H / 2.0f;
    float max_y = WIN_H - PADDLE_H / 2.0f;

    if (g->left_y  < min_y) g->left_y  = min_y;
    if (g->left_y  > max_y) g->left_y  = max_y;
    if (g->right_y < min_y) g->right_y = min_y;
    if (g->right_y > max_y) g->right_y = max_y;
}

static void update_trail(Game *g, float dt)
{
    g->trail_timer += dt;
    if (g->trail_timer < TRAIL_INTERVAL) {
        return;
    }
    g->trail_timer -= TRAIL_INTERVAL;

    /* shift everything one slot older, newest goes at index 0 */
    memmove(&g->trail_x[1], &g->trail_x[0], (TRAIL_LEN - 1) * sizeof(float));
    memmove(&g->trail_y[1], &g->trail_y[0], (TRAIL_LEN - 1) * sizeof(float));

    g->trail_x[0] = g->x;
    g->trail_y[0] = g->y;

    if (g->trail_count < TRAIL_LEN) {
        g->trail_count++;
    }
}

void game_update(Game *g, float dt, Input in)
{
    if (g->paused) {
        dt = 0.0f;
    }

    g->blink += dt;
    if (g->shake_l > 0.0f) g->shake_l -= dt;
    if (g->shake_r > 0.0f) g->shake_r -= dt;

    update_ball(g, dt);
    update_paddles(g, dt, in);
    update_trail(g, dt);
    particles_update(dt);
}

void game_render(const Game *g)
{
    for (float dy = 10.0f; dy < WIN_H; dy += 30.0f) {
        draw_rect(WIN_W / 2.0f, dy, 4.0f, 16.0f, 0.4f, 0.4f, 0.4f);
    }

    float off_l = (g->shake_l > 0.0f) ? sinf(g->shake_l * SHAKE_FREQ) * SHAKE_AMP * (g->shake_l / SHAKE_TIME) : 0.0f;
    float off_r = (g->shake_r > 0.0f) ? sinf(g->shake_r * SHAKE_FREQ) * SHAKE_AMP * (g->shake_r / SHAKE_TIME) : 0.0f;

    if (!g->winner) {
        for (int i = g->trail_count - 1; i >= 0; i--) {
            float f = 1.0f - (float) (i + 1) / (float) (TRAIL_LEN + 1);
            float r = BG_R + (1.0f - BG_R) * f;
            float gr = BG_G + (1.0f - BG_G) * f;
            float b = BG_B + (1.0f - BG_B) * f;
            draw_rect(g->trail_x[i], g->trail_y[i], BALL_SIZE * f, BALL_SIZE * f, r, gr, b);
        }
    }

    particles_draw();

    draw_rect(LEFT_X  + off_l, g->left_y,  PADDLE_W, PADDLE_H, 1.0f, 1.0f, 1.0f);
    draw_rect(RIGHT_X + off_r, g->right_y, PADDLE_W, PADDLE_H, 1.0f, 1.0f, 1.0f);

    if (!g->winner) {
        draw_rect(g->x, g->y, BALL_SIZE, BALL_SIZE, 1.0f, 0.8f, 0.2f);
    }

    int blink_off = fmodf(g->blink, 0.6f) >= 0.3f;

    if (!(g->winner == 1 && blink_off)) {
        text_draw_int(g->score_l, WIN_W / 4.0f, WIN_H - 50.0f, 10.0f);
    }
    if (!(g->winner == 2 && blink_off)) {
        text_draw_int(g->score_r, WIN_W * 3.0f / 4.0f, WIN_H - 50.0f, 10.0f);
    }

    if (g->winner) {
        text_draw(g->winner == 1 ? "LEFT WINS" : "RIGHT WINS", WIN_W / 2.0f, WIN_H / 2.0f + 40.0f, 8.0f);
        text_draw("PRESS R TO RESTART", WIN_W / 2.0f, WIN_H / 2.0f - 40.0f, 4.0f);
    }

    if (g->paused) {
        draw_rect(WIN_W / 2.0f - 16.0f, WIN_H / 2.0f, 12.0f, 50.0f, 1.0f, 1.0f, 1.0f);
        draw_rect(WIN_W / 2.0f + 16.0f, WIN_H / 2.0f, 12.0f, 50.0f, 1.0f, 1.0f, 1.0f);
    }
}