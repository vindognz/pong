#include "particles.h"

#include "gfx.h"

#include <math.h>
#include <stdlib.h>

#define MAX_PARTICLES 64

typedef struct {
    float x, y, vx, vy;
    float life, max_life;
} Particle;

static Particle particles[MAX_PARTICLES];

static float frand(void)
{
    return (float) rand() / (float) RAND_MAX;
}

void particles_spawn_puff(float x, float y, float dir, float spread)
{
    int to_spawn = 24;
    for (int i = 0; i < MAX_PARTICLES && to_spawn > 0; i++) {
        if (particles[i].life > 0.0f) {
            continue;
        }

        float angle = (frand() - 0.5f) * 2.0f; // spread around the outward direction
        float speed = 40.0f + frand() * 120.0f;
        particles[i].x = x;
        particles[i].y = y + (frand() - 0.5f) * spread;
        particles[i].vx = dir * speed * cosf(angle);
        particles[i].vy = speed * sinf(angle);
        particles[i].max_life = 0.5f + frand() * 0.4f;
        particles[i].life = particles[i].max_life;
        to_spawn--;
    }
}

void particles_update(float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life <= 0.0f) {
            continue;
        }

        particles[i].life -= dt;
        particles[i].x += particles[i].vx * dt;
        particles[i].y += particles[i].vy * dt;
        particles[i].vx -= particles[i].vx * 3.0f * dt; // drag
        particles[i].vy -= particles[i].vy * 3.0f * dt;
    }
}

void particles_draw(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life <= 0.0f) {
            continue;
        }

        float t = particles[i].life / particles[i].max_life; // 1 -> 0
        float size = 8.0f + 24.0f * (1.0f - t);
        draw_rect_a(particles[i].x, particles[i].y, size, size, 0.8f, 0.8f, 0.85f, 0.5f * t);
    }
}
