/* Copyright (c) 2026 bhgv
 * EN: Drive expandable Watch and verify copied pages using the SDL clipboard.
 * RU: Управлять раскрытием Watch и проверять страницы через буфер обмена SDL.
 */

static unsigned int watch_phase; /* Resumed test steps for the current stop. */
static unsigned int watch_pages; /* Number of explicitly requested pages. */


/* EN: Test whether the latest copied Watch text has the expected exact member.
 * RU: Проверить точное поле в последнем скопированном тексте Watch. */
static int copied_watch(const char *member)
{
    char *text = SDL_GetClipboardText();
    const int found = text && strstr(text, member) != NULL;
    SDL_free(text);
    return found;
}


/* EN: Open the caller's copied array, page up to its tail and return to Locals.
 * RU: Раскрыть скопированный массив вызывающего кадра, дочитать конец и вернуться к Locals. */
static int check_watch(SDL_Renderer *renderer)
{
    switch (watch_phase)
    {
    case 0:
        chord(SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    case 1:
        if (pixel(renderer, 791, 380) != 0x243b52)
        {
            return 0;
        }
        chord(SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        chord(SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 2:
        if (!copied_watch("[0]  1000"))
        {
            return 0;
        }
        if (copied_watch("[47]  1047"))
        {
            fputs("Watch fixture did not require a page\n", stderr);
            exit(2);
        }
        puts("PASS AS3 Watch expanded the caller's captured array");
        chord(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 3:
        if (!copied_watch("[47]  1047"))
        {
            if (++watch_pages > 8)
            {
                fputs("Watch did not copy the final array field\n", stderr);
                exit(2);
            }
            chord(SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return 0;
        }
        puts("PASS AS3 Watch loaded additional fields from the stopped guest");
        chord(SDLK_LEFT, SDL_SCANCODE_LEFT, KMOD_NONE);
        chord(SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    default:
        return pixel(renderer, 791, 380) == 0x233d48;
    }
    fflush(stdout);
    ++watch_phase;
    return 0;
}
