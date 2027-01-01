/* Copyright (c) 2026 bhgv
 * EN: Check the project rows during tab selection and the final restored source clipboard.
 * RU: Проверить строки проекта при выборе вкладки и буфер обмена восстановленного исходника.
 */

#include <limits.h>

static SDL_Renderer *project_close_renderer; /* Owner of the window to close after the verified copy. */
static const char *project_close_text; /* Expected clipboard bytes with static storage. */


/* EN: Finish the replay when the verified copy arrives, even if the pixels stay identical.
 * RU: Завершить сценарий при подтверждённом копировании, даже если пиксели не изменились. */
static void project_close_after_copy(SDL_Renderer *renderer, const char *source)
{
    project_close_renderer = renderer;
    project_close_text = source;
}


/* EN: Forward every clipboard write and close only after reading back the final exact source.
 * RU: Передать каждую запись в буфер и закрыть окно после чтения точного текста исходника. */
int SDLCALL SDL_SetClipboardText(const char *text)
{
    static int (SDLCALL *set_text)(const char *);
    if (!set_text)
    {
        void *symbol = dlsym(RTLD_NEXT, "SDL_SetClipboardText");
        memcpy(&set_text, &symbol, sizeof(set_text));
    }
    const int status = set_text(text);
    if (status == 0 && project_close_renderer && text && strcmp(project_close_text, text) == 0 &&
        copied(project_close_text))
    {
        SDL_Renderer *renderer = project_close_renderer;
        project_close_renderer = NULL;
        project_close_text = NULL;
        puts("PASS AS3 recent source menu restored the previously viewed tab");
        close_native_window(renderer);
    }
    return status;
}


/* EN: Delimit each actual project frame before sampling pixels and queuing more input.
 * RU: Отметить начало каждого показа проекта до чтения пикселей и отправки новых событий. */
static void project_present_marker(void)
{
    if (getenv("FVM_REPLAY_PROJECT_SOURCE_TIMING"))
    {
        fputs("FVM_PROJECT_PRESENT\n", stderr);
    }
}


/* EN: Recognize visible project rows whether or not they have pointer hover.
 * RU: Узнать видимую строку проекта независимо от наведения указателя. */
static int project_row(SDL_Renderer *renderer, int y)
{
    const unsigned color = pixel(renderer, 923, y);
    return color == 0xf6f9fc || color == 0xe9f3fb;
}


/* EN: Sample the first frame showing a different tab, before a rescan could refill it.
 * RU: Проверить первый кадр с другой выбранной вкладкой, до повторного обхода проекта. */
static int project_switch(SDL_Renderer *renderer)
{
    static int phase;
    static Uint64 sent;
    static int selections;
    if (!selections)
    {
        const int measure = getenv("FVM_REPLAY_PROJECT_LONG_ENTRY") != NULL;
        const char *configured = measure ? getenv("FVM_REPLAY_PROJECT_SELECTIONS") : NULL;
        selections = measure ? 34 : getenv("FVM_REPLAY_PROJECT_SOURCE_WARM") ? 6 : 2;
        if (configured)
        {
            /* EN: Keep the two warm-up clicks and finish on the original tab.
             * RU: Сохранить два прогревочных клика и закончить на исходной вкладке. */
            char *end = NULL;
            const long count = strtol(configured, &end, 10);
            if (*end || count < 4 || count > INT_MAX || count % 2)
            {
                fprintf(stderr, "Expected an even source tab selection count in [4, %d]\n", INT_MAX);
                exit(2);
            }
            selections = (int)count;
        }
    }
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
    else if (phase > 0 && ((phase % 2 && second == selected && first != selected) ||
                          (!(phase % 2) && first == selected && second != selected)))
    {
        const double ms = 1000.0 * (SDL_GetPerformanceCounter() - sent) / SDL_GetPerformanceFrequency();
        if (!listed)
        {
            fprintf(stderr, "Project rows disappeared on acknowledged tab selection after %.1f ms\n", ms);
            exit(2);
        }
        fprintf(stderr, "Project tab selection %d %.3f ms with the same file rows\n", phase, ms);
        if (phase == selections)
        {
            puts("PASS AS3 tab switches kept the indexed project rows visible");
            return 1;
        }
        sent = SDL_GetPerformanceCounter();
        click(phase % 2 ? 250 : 432, 50);
        ++phase;
    }
    return 0;
}
