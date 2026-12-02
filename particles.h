#ifndef PARTICLES_H
#define PARTICLES_H

/* Spawns a burst of smoke at (x, y) drifting in direction dir (+1 = right, -1 = left).
 * Spread is the vertical range the puffs start in. */

void particles_spawn_puff(float x, float y, float dir, float spread);
void particles_update(float dt);
void particles_draw(void);

#endif