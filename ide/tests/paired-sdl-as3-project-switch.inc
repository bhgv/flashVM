/* Copyright (c) 2026 bhgv
 * EN: Check that the selected project's rows survive both directions of tab selection.
 * RU: Проверить сохранность строк проекта при переключении вкладок в обе стороны.
 */


/* EN: Sample the first frame showing a different tab, before a rescan could refill it.
 * RU: Проверить первый кадр с другой выбранной вкладкой, до повторного обхода проекта. */
static int project_switch(SDL_Renderer *renderer)
{
    static int phase;
    static Uint64 sent;
    const unsigned selected = 0xb7d9e7;
    const unsigned first = pixel(renderer, 250, 50);
    const unsigned second = pixel(renderer, 432, 50);
    const int listed = project_row(renderer, 153) && project_row(renderer, 176);
    if (phase == 0 && listed && first == selected)
    {
        sent = SDL_GetPerformanceCounter();
        click(432, 50);
        ++phase;
    }
    else if ((phase == 1 && second == selected && first != selected) ||
             (phase == 2 && first == selected && second != selected))
    {
        const double ms = 1000.0 * (SDL_GetPerformanceCounter() - sent) / SDL_GetPerformanceFrequency();
        if (!listed)
        {
            fprintf(stderr, "Project rows disappeared on acknowledged tab selection after %.1f ms\n", ms);
            exit(2);
        }
        fprintf(stderr, "Project tab selection %d %.1f ms with the same file rows\n", phase, ms);
        if (phase == 2)
        {
            puts("PASS AS3 tab switches kept the indexed project rows visible");
            return 1;
        }
        sent = SDL_GetPerformanceCounter();
        click(250, 50);
        ++phase;
    }
    return 0;
}
