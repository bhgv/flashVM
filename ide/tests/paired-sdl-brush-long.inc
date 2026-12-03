/* Copyright (c) 2026 bhgv
 * EN: Generate one continuous, self-crossing SDL brush gesture.
 * RU: Сформировать один непрерывный самопересекающийся жест SDL.
 */

#define BRUSH_LONG_BOWS 10U /* Each bow encloses a distinct white region. */
#define BRUSH_LONG_BENDS 3U /* Three top connectors also retain a bend. */

static const SDL_Point brush_bow[] = { /* One bow with small turns preserved by simplification. */
    {0, 0}, {3, 8}, {13, 12}, {14, 22}, {23, 25}, {25, 35}, {32, 40},
    {26, 37}, {19, 43}, {13, 37}, {6, 43}, {0, 40},
    {9, 34}, {11, 22}, {21, 18}, {23, 6}, {32, 0}
};
static SDL_Point brush_long[BRUSH_LONG_BOWS * SDL_arraysize(brush_bow) + BRUSH_LONG_BENDS]; /* Screen samples. */


/* EN: Lay out two rows of crossed bows, reversing direction in the second row.
 * RU: Разместить пересечения в двух рядах и поменять направление во втором. */
static void build_long_brush(void)
{
    unsigned bow;
    unsigned index = 0;
    for (bow = 0; bow < BRUSH_LONG_BOWS; ++bow)
    {
        int lower = bow >= BRUSH_LONG_BOWS / 2;
        int column = lower ? (int)(BRUSH_LONG_BOWS - bow - 1) : (int)bow;
        int x = 170 + 45 * column + 32 * lower;
        int y = 114 + 60 * lower;
        unsigned point;
        for (point = 0; point < SDL_arraysize(brush_bow); ++point)
        {
            brush_long[index].x = x + (1 - 2 * lower) * brush_bow[point].x;
            brush_long[index].y = y + brush_bow[point].y;
            ++index;
        }
        if (bow < BRUSH_LONG_BENDS)
        {
            brush_long[index].x = x + 38;
            brush_long[index].y = y - 4;
            ++index;
        }
    }
}
