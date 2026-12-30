/* Copyright (c) 2026 bhgv
 * EN: Drive expandable Watch and verify copied pages using the SDL clipboard.
 * RU: Управлять раскрытием Watch и проверять страницы через буфер обмена SDL.
 */
#include "paired-sdl-as3-inspector.inc"

static unsigned int watch_phase; /* Resumed test steps for the current stop. */
static unsigned int watch_pages; /* Number of explicitly requested pages. */
static int watch_closed_guest;   /* Close queued for the first page at the retained stop. */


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
        inspector_action(0, SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        break;
    case 1:
        if (pixel(renderer, 791, 380) != 0x243b52)
        {
            return 0;
        }
        inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        inspector_action(2, SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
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
        if (getenv("FVM_REPLAY_WATCH_FORMULA"))
        {
            SDL_SetClipboardText("samples[47] + 1");
            chord(SDLK_v, SDL_SCANCODE_V, KMOD_CTRL);
            break;
        }
        inspector_action(4, SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
        if (getenv("FVM_REPLAY_MOVIE_CLOSE_WATCH") != NULL)
        {
            click(774, 81);
            puts("PASS guest Close clicked with a retained Watch page request");
            watch_closed_guest = 1;
        }
        else
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        }
        break;
    case 3:
        if (getenv("FVM_REPLAY_WATCH_FORMULA") && !copied_watch("= samples[47] + 1 = 1048"))
        {
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return 0;
        }
        if (!copied_watch("[47]  1047"))
        {
            if (copied_watch("Reading fields"))
            {
                inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
                return 0;
            }
            if (++watch_pages > 8)
            {
                fputs("Watch did not copy the final array field\n", stderr);
                exit(2);
            }
            inspector_action(4, SDLK_PAGEDOWN, SDL_SCANCODE_PAGEDOWN, KMOD_NONE);
            inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
            return 0;
        }
        puts("PASS AS3 Watch loaded additional fields from the stopped guest");
        inspector_action(8, SDLK_F2, SDL_SCANCODE_F2, KMOD_NONE);
        break;
    case 4:
        if (pixel(renderer, 791, 424) != 0x395769)
        {
            return 0;
        }
        type_text("no");
        inspector_action(0, SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
        break;
    case 5:
        if (pixel(renderer, 791, 424) != 0x623b36)
        {
            return 0;
        }
        inspector_action(2, SDLK_a, SDL_SCANCODE_A, KMOD_CTRL);
        type_text("9090");
        inspector_action(0, SDLK_F7, SDL_SCANCODE_F7, KMOD_NONE);
        if (getenv("FVM_REPLAY_MOVIE_CLOSE_EDIT") != NULL)
        {
            click(774, 81);
            puts("PASS guest Close clicked with a stopped array write queued");
            watch_closed_guest = 1;
        }
        break;
    case 6:
        if (pixel(renderer, 791, 424) == 0x395769 || pixel(renderer, 791, 424) == 0x623b36)
        {
            return 0;
        }
        inspector_action(6, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_CTRL);
        inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        inspector_action(2, SDLK_RIGHT, SDL_SCANCODE_RIGHT, KMOD_NONE);
        inspector_action(5, SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
        break;
    case 7:
        if (!copied_watch("[0]  9090"))
        {
            return 0;
        }
        puts("PASS AS3 Watch replaced a stopped array value and read it from the fresh VM snapshot");
        if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
        {
            click(907, 349);
            click(670, 447);
            click(907, 349);
            click(670, 479);
        }
        else
        {
            chord(SDLK_3, SDL_SCANCODE_3, KMOD_CTRL);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        }
        break;
    case 8:
        if (!copied_watch("0b10001110000010"))
        {
            return 0;
        }
        puts("PASS AS3 copied the edited SWF value in binary");
        inspector_action(1, SDLK_DOWN, SDL_SCANCODE_DOWN, KMOD_NONE);
        if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
        {
            click(907, 349);
            click(670, 575);
            click(907, 349);
            click(670, 479);
        }
        else
        {
            chord(SDLK_5, SDL_SCANCODE_5, KMOD_CTRL);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        }
        break;
    case 9:
        if (!copied_watch("0xc3a9"))
        {
            return 0;
        }
        if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
        {
            click(907, 349);
            click(670, 543);
            click(907, 349);
            click(670, 479);
        }
        else
        {
            chord(SDLK_4, SDL_SCANCODE_4, KMOD_CTRL);
            chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL | KMOD_SHIFT);
        }
        break;
    case 10:
        if (!copied_watch("\xc3\x83\xc2\xa9"))
        {
            return 0;
        }
        puts("PASS AS3 copied the exact bytes and Latin-1 view of a SWF string");
        if (getenv("FVM_REPLAY_INSPECTOR_SHELF") != NULL)
        {
            click(855, 349);
        }
        else
        {
            chord(SDLK_F12, SDL_SCANCODE_F12, KMOD_CTRL);
        }
        break;
    default:
        return pixel(renderer, 791, 380) == 0x233d48;
    }
    fflush(stdout);
    ++watch_phase;
    return 0;
}
