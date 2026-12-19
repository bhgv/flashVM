/* Copyright (c) 2026 bhgv
 * EN: Open the two native diagnostic reports and inspect their copied counters.
 * RU: Открыть два штатных диагностических отчёта и сверить скопированные счётчики.
 */


/* EN: Poll the native clipboard for the selected report without assuming reply timing.
 * RU: Дождаться выбранного отчёта в нативном буфере обмена без предположений о времени ответа. */
static int report_clipboard(const char *caption, const char *metric)
{
    char *text = SDL_GetClipboardText();
    const int ready = text != NULL && strncmp(text, caption, strlen(caption)) == 0 && strstr(text, metric) != NULL;
    SDL_free(text);
    if (!ready)
    {
        chord(SDLK_c, SDL_SCANCODE_C, KMOD_CTRL);
    }
    return ready;
}


/* EN: Activate Profile and StyxRPC through SDL and inspect the acknowledged panes.
 * RU: Вызвать Profile и StyxRPC вводом SDL и проверить подтверждённые панели. */
static void advance_reports(SDL_Renderer *renderer)
{
    switch (step)
    {
    case -2:
        if (pixel(renderer, 13, 93) != 0x30445b)
        {
            return;
        }
        click(25, 93);
        break;
    case -1:
        if (pixel(renderer, 85, 333) != 0x30445b)
        {
            return;
        }
        click(110, 333);
        break;
    case 0:
        if (!report_clipboard("Debug: profile\nFlashVM ", "Owner CPU "))
        {
            return;
        }
        puts("PASS AS3 copied the live native profile report");
        click(25, 93);
        break;
    case 1:
        if (pixel(renderer, 85, 364) != 0x30445b)
        {
            return;
        }
        click(110, 364);
        break;
    case 2:
        if (!report_clipboard("Debug: StyxRPC\nIDE link", "Turns "))
        {
            return;
        }
        puts("PASS AS3 copied the native StyxRPC report");
        click(25, 61);
        break;
    case 3:
        if (pixel(renderer, 85, 187) != 0x30445b)
        {
            return;
        }
        click(110, 187);
        break;
    default:
        return;
    }
    fflush(stdout);
    ++step;
}
