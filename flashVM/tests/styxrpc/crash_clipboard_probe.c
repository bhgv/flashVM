/* Copyright (c) 2026 bhgv
 * EN: Drive the paired report's controls through SDL and read the host clipboard back.
 * RU: Нажимать элементы отчёта через события SDL и читать результат из буфера хоста.
 */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef FVM_STYXRPC_ASYNC_RASTER
#include "../../src/render/movie_raster.h"
#endif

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


#ifdef FVM_STYXRPC_ASYNC_RASTER
typedef struct DamageProbe
{
    unsigned phase;      /* Active test viewport, advanced by AS traces. */
    unsigned settled;    /* Camera placements adopted by the native worker. */
    unsigned first;      /* First pane admissions in the initial viewport. */
    unsigned second;     /* Deferred pane admissions in the next viewport. */
    unsigned returned;   /* First pane admissions when its clipped pixels become visible. */
    unsigned unexpected; /* Fixture panes captured outside their expected view. */
    unsigned full_frames; /* Complete desktop draws during the measured viewports. */
} DamageProbe;

static DamageProbe damage_probe; /* Counters shared by the test owner and raster worker. */

FVM_Result __real_fvm_movie_raster_draw_desktop(FVM_MovieRaster *, FVM_RasterSurface *);
int __real_fvm_movie_raster_overlay_at(FVM_MovieRaster *, const FVM_MovieRaster *, const FVM_DesktopDamage *, int);
FVM_MovieRaster *__real_fvm_movie_camera_settle(const FVM_MovieCamera *, const FVM_MovieRaster *, double, double);


/* EN: Count any fallback to complete rasterization during the test viewports.
 * RU: Считать полные проходы растера в измеряемых областях просмотра. */
FVM_Result __wrap_fvm_movie_raster_draw_desktop(FVM_MovieRaster *job, FVM_RasterSurface *target)
{
    if (__atomic_load_n(&damage_probe.phase, __ATOMIC_RELAXED))
    {
        __atomic_add_fetch(&damage_probe.full_frames, 1, __ATOMIC_RELAXED);
    }
    return __real_fvm_movie_raster_draw_desktop(job, target);
}


/* EN: Count only fixture tile admissions, using distinct widths to identify them.
 * RU: Считать допуски тестовых плиток, различая их по ширине. */
int __wrap_fvm_movie_raster_overlay_at(FVM_MovieRaster *overlay, const FVM_MovieRaster *base,
    const FVM_DesktopDamage *damage, int replace)
{
    const int ok = __real_fvm_movie_raster_overlay_at(overlay, base, damage, replace);
    const unsigned phase = __atomic_load_n(&damage_probe.phase, __ATOMIC_RELAXED);
    if (phase && damage->width == 41U)
    {
        if (ok && phase == 1 && damage->y < 0)
        {
            ++damage_probe.first;
        }
        else if (ok && phase == 3 && damage->y >= 0)
        {
            ++damage_probe.returned;
        }
        else
        {
            ++damage_probe.unexpected;
        }
    }
    else if (phase && damage->width == 57U)
    {
        if (ok && phase == 2)
        {
            ++damage_probe.second;
        }
        else
        {
            ++damage_probe.unexpected;
        }
    }
    return ok;
}


/* EN: Count successful worker adoptions. The AS test checks both viewports after the workers return.
 * RU: Считать принятые камеры. AS проверяет обе области после возврата рабочих потоков. */
FVM_MovieRaster *__wrap_fvm_movie_camera_settle(const FVM_MovieCamera *camera, const FVM_MovieRaster *indicator,
    double x, double y)
{
    FVM_MovieRaster *settled = __real_fvm_movie_camera_settle(camera, indicator, x, y);
    if (settled)
    {
        __atomic_add_fetch(&damage_probe.settled, 1, __ATOMIC_RELAXED);
    }
    return settled;
}


/* EN: Observe phase markers emitted by the fixture on the owner.
 * RU: Принять тестовые метки этапов из потока владельца. */
static void damage_probe_trace(const void *bytes, size_t count)
{
    static const char first[] = "IDE_DAMAGE_FIRST_VIEW";
    static const char second[] = "IDE_DAMAGE_SECOND_VIEW";
    static const char back[] = "IDE_DAMAGE_BACK_VIEW";
    static const char done[] = "IDE_DAMAGE_DONE";
    if (count == sizeof(first) - 1 && !memcmp(bytes, first, count))
    {
        __atomic_store_n(&damage_probe.phase, 1, __ATOMIC_RELAXED);
    }
    else if (count == sizeof(second) - 1 && !memcmp(bytes, second, count))
    {
        __atomic_store_n(&damage_probe.phase, 2, __ATOMIC_RELAXED);
    }
    else if (count == sizeof(back) - 1 && !memcmp(bytes, back, count))
    {
        __atomic_store_n(&damage_probe.phase, 3, __ATOMIC_RELAXED);
    }
    else if (count == sizeof(done) - 1 && !memcmp(bytes, done, count))
    {
        unsigned settled = __atomic_load_n(&damage_probe.settled, __ATOMIC_RELAXED);
        unsigned full = __atomic_load_n(&damage_probe.full_frames, __ATOMIC_RELAXED);
        if (settled >= 3 && damage_probe.first == 1 && damage_probe.second == 1 &&
            damage_probe.returned == 1 && !damage_probe.unexpected && !full)
        {
            puts("PASS native desktop damage deferred the offscreen pane");
        }
        else
        {
            printf("FAIL native desktop damage settled=%u clipped=%u deferred=%u returned=%u unexpected=%u full=%u\n",
                settled, damage_probe.first, damage_probe.second, damage_probe.returned, damage_probe.unexpected, full);
        }
        __atomic_store_n(&damage_probe.phase, 0, __ATOMIC_RELAXED);
    }
}
#endif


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
#ifdef FVM_STYXRPC_ASYNC_RASTER
        damage_probe_trace(bytes, count);
#endif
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
