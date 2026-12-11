/* Copyright (c) 2026 bhgv
 * EN: Drive the paired report's controls through SDL and read the host clipboard back.
 * RU: Нажимать элементы отчёта через события SDL и читать результат из буфера хоста.
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t __real_fwrite(const void *bytes, size_t width, size_t count, FILE *file);
int __real_SDL_SetClipboardText(const char *text);


/* EN: Queue a mouse transition at report coordinates in the actual SDL window.
 * RU: Поставить событие мыши в координатах отчёта в реальном окне SDL. */
static void click_at(int x, int y)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.state = SDL_PRESSED;
    event.button.clicks = 1;
    event.button.x = x;
    event.button.y = y;
    SDL_PushEvent(&event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.state = SDL_RELEASED;
    SDL_PushEvent(&event);
}


/* EN: Send one real Ctrl shortcut to the paired view's SDL input queue.
 * RU: Поставить сочетание Ctrl в очередь SDL парного окна. */
static void clipboard_key(SDL_Keycode key)
{
    SDL_Event event;
    memset(&event, 0, sizeof(event));
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_LCTRL;
    event.key.keysym.mod = KMOD_LCTRL;
    SDL_PushEvent(&event);
    event.key.keysym.sym = key;
    event.key.keysym.mod = KMOD_CTRL;
    event.key.state = SDL_PRESSED;
    SDL_PushEvent(&event);
    event.type = SDL_KEYUP;
    event.key.state = SDL_RELEASED;
    SDL_PushEvent(&event);
    event.key.keysym.sym = SDLK_LCTRL;
    event.key.keysym.mod = KMOD_NONE;
    SDL_PushEvent(&event);
}


/* EN: Act only on exact observer commands and keep ordinary application traces unchanged.
 * RU: Обрабатывать только точные команды теста, сохраняя обычную трассировку. */
static void editor_clipboard_command(const void *bytes, size_t count)
{
    static const char paste[] = "IDE_CLIP_PASTE";
    static const char copy[] = "IDE_CLIP_COPY";
    static const char cut[] = "IDE_CLIP_CUT";
    static const char empty[] = "IDE_CLIP_EMPTY";
    if (count == sizeof(paste) - 1 && !memcmp(bytes, paste, count))
    {
        if (__real_SDL_SetClipboardText("outside \xd0\x96\r\nline") == 0)
        {
            clipboard_key(SDLK_v);
        }
    }
    else if (count == sizeof(copy) - 1 && !memcmp(bytes, copy, count))
    {
        clipboard_key(SDLK_a);
        clipboard_key(SDLK_c);
    }
    else if (count == sizeof(cut) - 1 && !memcmp(bytes, cut, count))
    {
        clipboard_key(SDLK_x);
    }
    else if (count == sizeof(empty) - 1 && !memcmp(bytes, empty, count))
    {
        if (__real_SDL_SetClipboardText("") == 0)
        {
            clipboard_key(SDLK_v);
        }
    }
}


/* EN: At (x, y), overscroll the selected desktop edge and reverse before SDL drains the burst.
 * RU: В точке (x, y) прокрутить стол за выбранный край и развернуться до обработки очереди SDL. */
static void desktop_wheel_burst(int x, int y, int toward_bottom)
{
    SDL_Event event;
    unsigned index;
    const unsigned steps = toward_bottom ? 512U : 96U;
    const int direction = toward_bottom ? -1 : 1;
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEMOTION;
    event.motion.x = x;
    event.motion.y = y;
    SDL_PushEvent(&event);
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEWHEEL;
#if SDL_VERSION_ATLEAST(2, 26, 0)
    event.wheel.mouseX = x;
    event.wheel.mouseY = y;
#endif
    for (index = 0; index <= steps; ++index)
    {
        event.wheel.y = index == steps ? -direction : direction;
#if SDL_VERSION_ATLEAST(2, 0, 18)
        event.wheel.preciseY = (float)event.wheel.y;
#endif
        if (SDL_PushEvent(&event) != 1)
        {
            fputs("FAIL desktop SDL wheel injection\n", stderr);
            return;
        }
    }
    if (toward_bottom)
    {
        puts("PASS native SDL wheel burst queued");
    }
}


/* EN: Preserve the real trace, using only the fixture's marker as an input command.
 * RU: Сохранить штатную трассировку, используя только метку теста как команду ввода. */
size_t __wrap_fwrite(const void *bytes, size_t width, size_t count, FILE *file)
{
    static const char prefix[] = "CRASH_CLICK ";
    static const char wheel[] = "DESKTOP_WHEEL ";
    char command[96];
    if (file == stdout && width == 1 && count >= sizeof(prefix) && count < sizeof(command) &&
        !memcmp(bytes, prefix, sizeof(prefix) - 1))
    {
        int x, y;
        memcpy(command, bytes, count);
        command[count] = 0;
        if (sscanf(command + sizeof(prefix) - 1, "%d %d", &x, &y) == 2)
        {
            click_at(x, y);
        }
    }
    if (file == stdout && width == 1)
    {
        editor_clipboard_command(bytes, count);
        if (count >= sizeof(wheel) && count < sizeof(command) && !memcmp(bytes, wheel, sizeof(wheel) - 1))
        {
            int x, y;
            int toward_bottom = 0;
            memcpy(command, bytes, count);
            command[count] = 0;
            if (sscanf(command + sizeof(wheel) - 1, "%d %d %d", &x, &y, &toward_bottom) >= 2)
            {
                desktop_wheel_burst(x, y, toward_bottom);
            }
        }
    }
    return __real_fwrite(bytes, width, count, file);
}


/* EN: Call the real SDL clipboard setter and verify exact round-trip text.
 * RU: Вызвать штатную запись SDL и проверить точное чтение всего текста. */
int __wrap_SDL_SetClipboardText(const char *text)
{
    const int result = __real_SDL_SetClipboardText(text);
    if (!result && !strcmp(text, "outside \xd0\x96\nline"))
    {
        static unsigned copies = 0; /* Exact text from the copy and cut fixtures. */
        char *copied = SDL_GetClipboardText();
        if (copied && !strcmp(copied, text))
        {
            ++copies;
            puts(copies == 1 ? "PASS editor copy reached SDL" : "PASS editor cut reached SDL");
        }
        SDL_free(copied);
    }
    if (!result && strstr(text, "diagnosticLeaf") && strstr(text, "Clipboard tail probe"))
    {
        char *copied = SDL_GetClipboardText();
        if (copied && !strcmp(copied, text))
        {
            const char *path = getenv("FVM_IDE_CLIPBOARD_EXPECTED");
            if (path)
            {
                FILE *expected = fopen(path, "wb");
                if (expected)
                {
                    const size_t size = strlen(text);
                    if (fwrite(text, 1, size, expected) != size)
                    {
                        fputs("clipboard peer fixture: incomplete expected file\n", stderr);
                    }
                    fclose(expected);
                }
            }
            puts("PASS SDL clipboard readback matches the complete report");
        }
        SDL_free(copied);
    }
    return result;
}
