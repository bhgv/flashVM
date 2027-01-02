/* Copyright (c) 2026 bhgv
 * EN: Exercise the source-built FileWindow on the SDL owner with both VM modes.
 * RU: Проверить собранное из исходников окно FileWindow у владельца SDL в обоих режимах VM.
 */
#define _POSIX_C_SOURCE 200809L
#include "../linux/file_chooser_swf.h"
#include "flashvm/flashvm.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <utime.h>
#include <errno.h>
#include <string.h>


/* EN: Identify the visible chooser through its own SDL window event.
 * RU: Найти видимый диалог по собственному событию окна SDL. */
static Uint32 prompt_id(void)
{
    SDL_Event event;
    SDL_PumpEvents();
    while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_WINDOWEVENT, SDL_WINDOWEVENT) == 1)
    {
        if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SHOWN)
        {
            SDL_Window *window = SDL_GetWindowFromID(event.window.windowID);
            if (window && !strncmp(SDL_GetWindowTitle(window), "FlashVM:", 8))
            {
                return event.window.windowID;
            }
        }
    }
    return 0;
}


/* EN: Activate a visible row by delivering the same SDL pointer records as the owner.
 * RU: Активировать строку теми же событиями указателя SDL, что доставляет владелец. */
static int click(FVM_FileWindow *prompt, Uint32 id, int x, int y)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_MOUSEMOTION;
    event.motion.windowID = id;
    event.motion.x = x;
    event.motion.y = y;
    if (!fvm_file_window_event(prompt, &event))
    {
        return 0;
    }
    SDL_zero(event);
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.windowID = id;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    if (!fvm_file_window_event(prompt, &event))
    {
        return 0;
    }
    event.type = SDL_MOUSEBUTTONUP;
    return fvm_file_window_event(prompt, &event);
}


/* EN: Deliver a non-repeated key to the chooser to exercise its registered AS3 callback.
 * RU: Доставить клавишу без повтора для проверки зарегистрированного колбэка AS3. */
static int key(FVM_FileWindow *prompt, Uint32 id, SDL_Keycode code)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_KEYDOWN;
    event.key.windowID = id;
    event.key.keysym.sym = code;
    return fvm_file_window_event(prompt, &event);
}


/* EN: Select the first visible file, then open a fresh chooser and cancel it.
 * RU: Выбрать первый видимый файл, затем открыть новый диалог и отменить его. */
static int exercise(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_FileWindow *prompt;
    FVM_FilePaths *paths = 0;
    Uint32 id;
    const char *leaf;
    int good;
    prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    id = prompt ? prompt_id() : 0;
    good = id && click(prompt, id, 40, 184) && key(prompt, id, SDLK_RETURN) && fvm_file_window_poll(prompt) > 0;
    if (good)
    {
        paths = fvm_file_window_take(prompt);
    }
    leaf = paths ? strrchr(paths->file, '/') : 0;
    good = good && leaf && !strcmp(leaf, "/input.txt") && !paths->next;
    fvm_file_window_free(paths);
    fvm_file_window_close(prompt);
    if (!good)
    {
        fputs("native chooser did not select input.txt\n", stderr);
        return 0;
    }

    prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    id = prompt ? prompt_id() : 0;
    good = id && key(prompt, id, SDLK_ESCAPE) && fvm_file_window_poll(prompt) < 0;
    if (!good)
    {
        fputs("native chooser did not cancel\n", stderr);
    }
    fvm_file_window_close(prompt);
    return good;
}


/* EN: Send one modifier-key shortcut or typed ASCII chunks through SDL.
 * RU: Передать сочетание клавиш или порции ASCII через SDL. */
static int shortcut(FVM_FileWindow *prompt, Uint32 id, SDL_Keycode code)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_KEYDOWN;
    event.key.windowID = id;
    event.key.keysym.sym = code;
    event.key.keysym.mod = KMOD_CTRL;
    return fvm_file_window_event(prompt, &event);
}


/* EN: Send a literal source string using bounded SDL text records.
 * RU: Передать буквальную строку ограниченными событиями ввода SDL. */
static int type_text(FVM_FileWindow *prompt, Uint32 id, const char *text)
{
    SDL_Event event;
    size_t length;
    while (*text)
    {
        SDL_zero(event);
        event.type = SDL_TEXTINPUT;
        event.text.windowID = id;
        length = strlen(text);
        if (length >= sizeof(event.text.text))
        {
            length = sizeof(event.text.text) - 1;
        }
        memcpy(event.text.text, text, length);
        if (!fvm_file_window_event(prompt, &event))
        {
            return 0;
        }
        text += length;
    }
    return 1;
}


/* EN: Confirm a visible row and check the exact delivered suffix; free prompt.
 * RU: Подтвердить строку и точный результат, освободить диалог. */
static int selected(FVM_FileWindow *prompt, Uint32 id, int x, int y, const char *expected)
{
    FVM_FilePaths *paths = 0;
    int good = prompt && id && click(prompt, id, x, y) && key(prompt, id, SDLK_RETURN) &&
        fvm_file_window_poll(prompt) > 0;
    if (good)
    {
        paths = fvm_file_window_take(prompt);
    }
    if (!paths || paths->next || strlen(paths->file) < strlen(expected) ||
        strcmp(paths->file + strlen(paths->file) - strlen(expected), expected))
    {
        fprintf(stderr, "expected %s, selected %s\n", expected, paths ? paths->file : "(none)");
        good = 0;
    }
    fvm_file_window_free(paths);
    fvm_file_window_close(prompt);
    return good;
}


/* EN: Create deterministic file sizes and timestamps in an isolated directory.
 * RU: Создать файлы с заданными размерами и датами в отдельном каталоге. */
static int fixture(const char *name, unsigned int bytes, time_t modified)
{
    FILE *stream = fopen(name, "wb");
    struct utimbuf times;
    unsigned int i;
    if (!stream)
    {
        return 0;
    }
    for (i = 0; i < bytes; ++i)
    {
        if (fputc('x', stream) == EOF)
        {
            fclose(stream);
            return 0;
        }
    }
    if (fclose(stream))
    {
        return 0;
    }
    times.actime = times.modtime = modified;
    return utime(name, &times) == 0;
}


/* EN: Exercise both sort directions, details, compact and icon geometry.
 * RU: Проверить направления сортировки, подробности, краткий вид и значки. */
static int sort_case(FVM_DesktopWindow *view, FVM_Context *context, int header, int reverse,
    int layout, const char *expected)
{
    FVM_FileWindow *prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    Uint32 id = prompt ? prompt_id() : 0;
    int good = id && click(prompt, id, header, 153);
    if (good && reverse)
    {
        good = click(prompt, id, header, 153);
    }
    if (good && layout)
    {
        good = click(prompt, id, layout == 1 ? 664 : 756, 96);
    }
    if (!good)
    {
        fvm_file_window_close(prompt);
        return 0;
    }
    /* EN/RU: Optional development screenshot, never a build asset / Не ресурс сборки. */
    if (getenv("FLASHVM_CHOOSER_SCREENSHOT") && layout == 0 && !reverse && header == 485)
    {
        SDL_Window *window = SDL_GetWindowFromID(id);
        SDL_Renderer *renderer = SDL_GetRenderer(window);
        SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 820, 560, 32, SDL_PIXELFORMAT_RGBA32);
        if (surface && renderer && !fvm_file_window_poll(prompt) &&
            SDL_RenderReadPixels(renderer, 0, SDL_PIXELFORMAT_RGBA32, surface->pixels, surface->pitch) == 0)
        {
            SDL_SaveBMP(surface, getenv("FLASHVM_CHOOSER_SCREENSHOT"));
        }
        SDL_FreeSurface(surface);
    }
    /* One directory always precedes files in this fixture. */
    return selected(prompt, id, layout == 2 ? 160 : 35, layout == 2 ? 210 : 204, expected);
}


/* EN: Verify live brace/bracket filtering with and without descendant search.
 * RU: Проверить живую маску со скобками, включая поиск по подпапкам. */
static int search_case(FVM_DesktopWindow *view, FVM_Context *context, int recursive)
{
    FVM_FileWindow *prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    Uint32 id = prompt ? prompt_id() : 0;
    int good = id && shortcut(prompt, id, SDLK_f) &&
        type_text(prompt, id, recursive ? "target[39].{txt,md}" : "b.{txt,as}");
    if (good && recursive)
    {
        good = click(prompt, id, 470, 94);
    }
    if (!good)
    {
        fvm_file_window_close(prompt);
        return 0;
    }
    return selected(prompt, id, 35, recursive ? 184 : 204, recursive ? "/nest/target3.md" : "/b.txt");
}


/* EN: Navigate a multi-component wildcard without granting its literal text.
 * RU: Перейти по маске пути, не выдавая её буквальный текст как путь. */
static int address_case(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_FileWindow *prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    Uint32 id = prompt ? prompt_id() : 0;
    char path[4096];
    int good = id && getcwd(path, sizeof(path)) && strlen(path) + 32 < sizeof(path);
    if (good)
    {
        strcat(path, "/n[ea]st/target?.{txt,md}");
        good = shortcut(prompt, id, SDLK_l) && type_text(prompt, id, path) &&
            key(prompt, id, SDLK_RETURN) && fvm_file_window_poll(prompt) == 0;
    }
    if (!good)
    {
        fvm_file_window_close(prompt);
        return 0;
    }
    return selected(prompt, id, 35, 184, "/nest/target3.md");
}


/* EN: Drive middle drag and touch contacts through the same SDL owner API.
 * RU: Передать движение СКМ и касания через общий API владельца SDL. */
static int middle_pan(FVM_FileWindow *prompt, Uint32 id)
{
    SDL_Event event;
    SDL_zero(event);
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.windowID = id;
    event.button.button = SDL_BUTTON_MIDDLE;
    if (!fvm_file_window_event(prompt, &event))
    {
        return 0;
    }
    SDL_zero(event);
    event.type = SDL_MOUSEMOTION;
    event.motion.windowID = id;
    event.motion.yrel = -120;
    if (!fvm_file_window_event(prompt, &event))
    {
        return 0;
    }
    SDL_zero(event);
    event.type = SDL_MOUSEBUTTONUP;
    event.button.windowID = id;
    event.button.button = SDL_BUTTON_MIDDLE;
    return fvm_file_window_event(prompt, &event);
}


/* EN: Each test finger moves up by a quarter of the viewport.
 * RU: Каждый тестовый контакт перемещается вверх на четверть окна. */
static int touch_pan(FVM_FileWindow *prompt, Uint32 id)
{
    SDL_Event event;
    unsigned int i;
    for (i = 0; i < 6; ++i)
    {
        SDL_zero(event);
        event.type = i < 2 ? SDL_FINGERDOWN : i < 4 ? SDL_FINGERMOTION : SDL_FINGERUP;
        event.tfinger.windowID = id;
        event.tfinger.touchId = 1;
        event.tfinger.fingerId = 10 + i % 2;
        event.tfinger.x = 0.3f + 0.1f * (i % 2);
        event.tfinger.y = i < 2 ? 0.75f : 0.50f;
        if (!fvm_file_window_event(prompt, &event))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Every scroll mechanism must expose the expected row, not only repaint.
 * RU: Каждый способ прокрутки должен открыть конкретную строку. */
static int scroll_case(FVM_DesktopWindow *view, FVM_Context *context, int how, const char *expected)
{
    FVM_FileWindow *prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    Uint32 id = prompt ? prompt_id() : 0;
    SDL_Event event;
    int good = id != 0;
    if (good && how == 0)
    {
        SDL_zero(event);
        event.type = SDL_MOUSEWHEEL;
        event.wheel.windowID = id;
        event.wheel.y = -1;
        good = fvm_file_window_event(prompt, &event);
    }
    else if (good && how == 1)
    {
        good = middle_pan(prompt, id);
    }
    else if (good && how == 2)
    {
        good = touch_pan(prompt, id);
    }
    else if (good)
    {
        good = click(prompt, id, 799, 474);
    }
    if (!good)
    {
        fvm_file_window_close(prompt);
        return 0;
    }
    return selected(prompt, id, 35, 184, expected);
}


/* EN: Visit nest, return and optionally advance to nest again.
 * RU: Открыть nest, вернуться и при необходимости снова пройти вперёд. */
static int history_case(FVM_DesktopWindow *view, FVM_Context *context, int forward)
{
    FVM_FileWindow *prompt = fvm_file_window_open(view, context, 0, 0, 0, 0, 0, 0);
    Uint32 id = prompt ? prompt_id() : 0;
    if (!id || !click(prompt, id, 42, 184) || !click(prompt, id, 42, 184) || !click(prompt, id, 24, 55) ||
        (forward && !click(prompt, id, 62, 55)))
    {
        fvm_file_window_close(prompt);
        return 0;
    }
    return selected(prompt, id, 35, forward ? 184 : 204, forward ? "/nest/target3.md" : "/a.z");
}


#include "native_file_image.inc"


/* EN: Run original model tests without depending on directory enumeration order.
 * RU: Проверить модель на собственных файлах независимо от порядка перечисления. */
static int rich_exercise(FVM_DesktopWindow *view, FVM_Context *context)
{
    char temp[] = ".chooser-test-XXXXXX";
    unsigned int i;
    int good;
    if (!mkdtemp(temp) || chdir(temp))
    {
        return 0;
    }
    good = image_case(view, context) && mkdir("nest", 0700) == 0 &&
        fixture("a.z", 5, 1700000000) && fixture("b.txt", 1, 1500000000) &&
        fixture("c.as", 12, 1600000000) && fixture("nest/target3.md", 3, 1700000000) &&
        fixture("nest/target9.txt", 9, 1700000000) &&
        symlink("nest", "nasty-link") == 0 && symlink("a.z", "0-link.txt") == 0;
    if (good)
    {
        good = sort_case(view, context, 485, 0, 0, "/c.as") &&
            sort_case(view, context, 570, 0, 1, "/b.txt") &&
            sort_case(view, context, 570, 1, 2, "/c.as") &&
            sort_case(view, context, 698, 0, 0, "/b.txt") &&
            sort_case(view, context, 698, 1, 0, "/a.z") &&
            search_case(view, context, 0) && search_case(view, context, 1) &&
            history_case(view, context, 0) && history_case(view, context, 1) && address_case(view, context);
    }
    unlink("nasty-link");
    unlink("0-link.txt");
    unlink("a.z");
    unlink("b.txt");
    unlink("c.as");
    unlink("nest/target3.md");
    unlink("nest/target9.txt");
    rmdir("nest");
    for (i = 0; good && i < 40; ++i)
    {
        char name[32];
        sprintf(name, "item%02u.txt", i);
        good = fixture(name, i, 1700000000);
    }
    if (good)
    {
        good = scroll_case(view, context, 0, "/item03.txt") &&
            scroll_case(view, context, 1, "/item06.txt") &&
            scroll_case(view, context, 2, "/item07.txt") &&
            scroll_case(view, context, 3, "/item25.txt");
    }
    for (i = 0; i < 40; ++i)
    {
        char name[32];
        sprintf(name, "item%02u.txt", i);
        unlink(name);
    }
    if (chdir("..") || rmdir(temp))
    {
        good = 0;
    }
    return good;
}


/* EN: Run one requested execution policy in the isolated test directory.
 * RU: Проверить один указанный режим исполнения в отдельном каталоге теста. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_DesktopWindow *view = 0;
    FVM_ExecutionMode mode;
    int good;
    if (argc != 2 || (strcmp(argv[1], "--no-jit") && strcmp(argv[1], "--jit")))
    {
        return 2;
    }
    mode = !strcmp(argv[1], "--jit") ? FVM_EXECUTION_JIT : FVM_EXECUTION_INTERPRETER;
    good = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_execution_set_mode(context, mode, 0) == FVM_OK;
    view = good ? fvm_desktop_window_open("Native chooser test", 320, 240) : 0;
    good = view && exercise(view, context) && rich_exercise(view, context);
    if (view)
    {
        fvm_desktop_window_close(view);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (good)
    {
        printf("PASS native file selection, sorts, search, scroll and cancellation (%s)\n", argv[1]);
    }
    return good ? 0 : 1;
}
