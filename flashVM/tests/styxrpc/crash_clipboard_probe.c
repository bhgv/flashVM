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


/* EN: Preserve the real trace, using only the fixture's marker as an input command.
 * RU: Сохранить штатную трассировку, используя только метку теста как команду ввода. */
size_t __wrap_fwrite(const void *bytes, size_t width, size_t count, FILE *file)
{
    static const char prefix[] = "CRASH_CLICK ";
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
    return __real_fwrite(bytes, width, count, file);
}


/* EN: Call the real SDL clipboard setter and verify exact round-trip text.
 * RU: Вызвать штатную запись SDL и проверить точное чтение всего текста. */
int __wrap_SDL_SetClipboardText(const char *text)
{
    const int result = __real_SDL_SetClipboardText(text);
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
