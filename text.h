#ifndef TEXT_H
#define TEXT_H

/* Draws centered on (cx, cy). px is the size of one font pixel in world units.
 * Supports A-Z and 0-9. Anything else is drawn as a gap. */

void text_draw(const char *s, float cx, float cy, float px);
void text_draw_int(int n, float cx, float cy, float px);

#endif