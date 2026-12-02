#include "text.h"

#include "gfx.h"

#include <stdio.h>
#include <string.h>

/* 3x5 font. One byte per row, top row first, bit 2 = left column.
 * Indices 0-25 = A-Z, 26-35 = 0-9. */

static const unsigned char font3x5[36][5] = {
    {2,5,7,5,5}, /* A */  {6,5,6,5,6}, /* B */  {3,4,4,4,3}, /* C */
    {6,5,5,5,6}, /* D */  {7,4,6,4,7}, /* E */  {7,4,6,4,4}, /* F */
    {3,4,5,5,3}, /* G */  {5,5,7,5,5}, /* H */  {7,2,2,2,7}, /* I */
    {1,1,1,5,2}, /* J */  {5,5,6,5,5}, /* K */  {4,4,4,4,7}, /* L */
    {5,7,7,5,5}, /* M */  {6,5,5,5,5}, /* N */  {2,5,5,5,2}, /* O */
    {6,5,6,4,4}, /* P */  {2,5,5,6,3}, /* Q */  {6,5,6,5,5}, /* R */
    {3,4,2,1,6}, /* S */  {7,2,2,2,2}, /* T */  {5,5,5,5,7}, /* U */
    {5,5,5,5,2}, /* V */  {5,5,7,7,5}, /* W */  {5,5,2,5,5}, /* X */
    {5,5,2,2,2}, /* Y */  {7,1,2,4,7}, /* Z */
    {7,5,5,5,7}, /* 0 */  {2,6,2,2,7}, /* 1 */  {7,1,7,4,7}, /* 2 */
    {7,1,7,1,7}, /* 3 */  {5,5,7,1,1}, /* 4 */  {7,4,7,1,7}, /* 5 */
    {7,4,7,5,7}, /* 6 */  {7,1,1,1,1}, /* 7 */  {7,5,7,5,7}, /* 8 */
    {7,5,7,1,7}, /* 9 */
};

static int glyph_index(char ch)
{
    if (ch >= 'A' && ch <= 'Z') return ch - 'A';
    if (ch >= '0' && ch <= '9') return 26 + (ch - '0');
    return -1;
}

void text_draw(const char *s, float cx, float cy, float px)
{
    int len = (int) strlen(s);
    float total_w = (float) (len * 4 - 1) * px;  // 3 columns + 1 gap per char
    float x0 = cx - total_w / 2.0f + px / 2.0f;

    for (int i = 0; i < len; i++) {
        int g = glyph_index(s[i]);
        if (g < 0) {
            continue;  // spaces (and anything unsupported) leave a gap
        }
        for (int row = 0; row < 5; row++) {
            for (int col = 0; col < 3; col++) {
                if ((font3x5[g][row] >> (2 - col)) & 1) {
                    draw_rect(x0 + (float) (i * 4 + col) * px,
                              cy + (float) (2 - row) * px,
                              px, px, 1.0f, 1.0f, 1.0f);
                }
            }
        }
    }
}

void text_draw_int(int n, float cx, float cy, float px)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", n);
    text_draw(buf, cx, cy, px);
}