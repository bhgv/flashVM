/* SDL2 window adapter for desktop targets. All event/render calls remain on main thread. */
#define SDL_MAIN_HANDLED /* OS entrypoints are supplied in frontend/{linux,windows,macos}. */
#include "window.h"
#include "window_model.h"
#include "flashvm/clip_actions.h"
#include "flashvm/stage.h"
#include "flashvm/cursor_image.h"
#include "flashvm/stage_fullscreen.h"
#include "../../src/avm2/stage_pointer_input.h"
#include "keyboard_sdl.h"
#include <SDL.h>
#ifdef FVM_DESKTOP_DVI1_PROVIDER
#include "window_dvi1.h"
#endif
#if defined(_WIN32) && defined(SDL_VIDEO_DRIVER_WINDOWS)
#include <SDL_syswm.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <limits.h>
#include <math.h>

#ifdef FVM_DESKTOP_FILE_CHOOSER
#include "../linux/file_chooser_swf.h"
#endif
#include "sdl_touch_state.inc"
#include "sdl_cursor_shape.inc"


/* Plain copied transition; contains no borrowed VM/SDL pointers. */
typedef struct FVM_DesktopEvent
{
    unsigned int kind;             /* Select a key or primary-pointer transition. */
    int from_touch;                /* Nonzero for a pointer copied from a finger. */
    FVM_MouseEventType mouse_type; /* Down/move/up when kind is the pointer variant. */
    double x, y;                   /* Logical coordinates captured at this event, before stage origin. */
    FVM_KeyboardState state;       /* Complete post-transition polling state. */
    double wheel_delta;            /* Signed vertical lines, used only by wheel entries. */
    double wheel_cross;            /* Signed horizontal lines for a paired source editor. */
    int pressed;                   /* One for physical down/repeat, zero for release. */
    unsigned int code;             /* Virtual key or button for direct input. */
    Uint32 time_ms;                /* Original SDL pointer timestamp. */
    char text[FVM_DESKTOP_INPUT_UTF8]; /* Copied committed text only for text events. */
    char *extended_composition; /* Owned SDL buffer for a long preedit packet. */
} FVM_DesktopEvent;


/* Own presentation objects in reverse-destruction order; retain no VM pointers. */
struct FVM_DesktopWindow
{
    int offscreen;          /* Timer-only raster sink; never poll another application's SDL events. */
    Uint32 subsystems;      /* SDL subsystem references acquired by this view only. */
#ifdef FVM_DESKTOP_FILE_CHOOSER
    FVM_FileWindow *prompt; /* Borrowed dialog / Заимствованный диалог. */
#endif
    SDL_Window *window;     /* Native OS window, owned until close. */
    SDL_Renderer *renderer; /* SDL software/accelerated presenter selected by SDL. */
    FVM_ModelTexture *producer; /* Shared private GLES context / Общий контекст GLES. */
    SDL_Texture *model_shown, *model_next; /* Current and pending poses / Текущая и следующая позы. */
    SDL_Texture *model_front; /* Overlapping desktop content / Содержимое поверх модели. */
    SDL_Rect model_dest, model_position; /* Shown and pending bounds / Границы двух поз. */
    int model_visible; /* Include both overlays on expose / Оба слоя при обновлении. */
    unsigned long model_frames; /* Completed SDL model presentations / Показанные кадры модели. */
    SDL_Texture *texture;   /* Streaming byte-order-independent RGBA texture. */
    unsigned int logical_width, logical_height; /* Fixed stage extent for SDL normalized touches. */
    DesktopTouch touch;       /* Copied multi-contact state for script-polled input. */
    int touch_active;          /* Suppress synthetic mouse input until contacts lift. */
    SDL_TouchID touch_device;  /* Borrowed numeric identity of the selected touch device. */
    SDL_FingerID touch_finger; /* Borrowed numeric identity of the selected contact. */
    FVM_SdlCursorShape cursor_shape; /* Owner-thread native shapes / Нативные формы потока владельца. */
    int cursor_inside;         /* Apply movie visibility only while the pointer belongs to this window. */
    int cursor_initial;        /* Saved SDL-global visibility restored before this host closes. */
    int cursor_applied;        /* Last issued visibility, avoiding redundant SDK calls. */
    int background;            /* Suspend timeline/audio while Android activity is not foreground. */
    FVM_DesktopInput input;    /* Own host state; SDL logical rendering also maps mouse-event positions. */
    FVM_DesktopEvent pending_events[FVM_DESKTOP_PENDING_EVENTS]; /* Native bounded transition FIFO. */
    unsigned long event_epoch;      /* Focus reset cancels an active entry batch, including reentrant changes. */
    unsigned long input_serial;     /* Changes whenever the opted-in input FIFO receives a new value. */
    size_t event_head, event_count; /* First pending transition and number of occupied slots. */
    int drag_motion;               /* Captured mouse moves only need the latest coordinates. */
    int preview_hover;             /* Keep only the latest unpressed motion during Test Movie. */
    FVM_Result event_error;         /* Latched overflow, never silently reported as successful delivery. */
    int pumping_events;             /* Reject recursive host pumping from a script/native handler. */
    int direct_input;               /* The scene pulls copied native input from the ordered FIFO. */
    int guest_input_blocked;        /* DisVM delegated input is exclusive. */
    int input_fenced;               /* Direct source resumed after route withdrawal. */
#ifdef FVM_DESKTOP_DVI1_PROVIDER
    DvmSdlInput *dvi1_source;        /* Borrowed explicit terminal producer. */
    double dvi1_origin_x;           /* Authored stage origin. */
    double dvi1_origin_y;           /* Authored stage origin. */
#endif
    int stage_close;                /* The paired Stage owns the native close request. */
    int stage_shortcuts;            /* The paired stage handles Escape and clipboard shortcuts. */
    unsigned int clipboard_key;     /* Clipboard shortcut being delivered to the paired stage. */
    int stage_wheel_axes;             /* Paired desktop opted into two-axis scroll. */
    const FVM_DesktopEvent *stage_wheel; /* Owner's current stack copy, only during dispatch. */
    size_t stage_wheel_remaining;      /* Previously queued events still available to fold. */
    size_t stage_wheel_folded;         /* Entries consumed by the editor during this call. */
#if defined(_WIN32) && defined(SDL_VIDEO_DRIVER_WINDOWS)
    HWND caption_window;          /* Borrowed Win32 handle until the caption hook is detached. */
    WNDPROC caption_original;      /* SDL's previous window procedure. */
    FVM_StageQuality caption_quality; /* Last synchronized quality for the menu radio items. */
    int caption_command;           /* Selected quality command awaiting the VM owner loop. */
    int caption_show_menu;         /* Whether to include the ordinary playback menu items. */
#endif
    int classic_stage;              /* Stage owns presentation and raw window input in this mode. */
    FVM_StageLayout stage_layout;   /* Last owner-thread layout, expressed in SDL window units. */
    unsigned int stage_frame_width; /* Authored width kept when rendering a viewport-sized frame. */
    unsigned int stage_frame_height; /* Authored height kept when rendering a viewport-sized frame. */
    int stage_raster_viewport;      /* Texture covers the visible area rather than the authored rectangle. */
    int stage_fullscreen_native;    /* Latest SDL-confirmed Stage mode, including during input dispatch. */
    FVM_StageFullscreenView stage_fullscreen; /* Last confirmed window mode and native crop. */
    int stage_window_width;         /* Width corresponding to the cached layout. */
    int stage_window_height;        /* Height corresponding to the cached layout. */
    int started_text;               /* This window acquired SDL text input and must end it. */
    int composition_active;        /* The last editing packet started a composition. */
    int composition_reset;         /* An input reset must cancel composition on the VM owner. */
    int text_unfocused;            /* A native focus loss has suspended movie text input. */
    unsigned int min_width, min_height; /* Native-pixel resize policy; zero selects the fixed stage. */
    unsigned int max_width, max_height; /* Largest emitted window sizes in native-pixel mode. */
    int ready;                      /* Nonzero after a complete upload; permits repaint without another VM tick. */
    int texture_invalid;            /* Defer lost-device storage recreation until foreground. */
    unsigned char *last_frame;      /* Owned packed RGBA snapshot; never a borrowed VM/raster pointer. */
    size_t last_frame_size;         /* Allocated snapshot bytes, logical width * height * RGBA bytes. */
};

#include "sdl_reference.inc"
#if defined(_WIN32) && defined(SDL_VIDEO_DRIVER_WINDOWS)
#include "sdl_window_caption_win32.inc"
#endif

/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_stage_wheel_axes(FVM_DesktopWindow *view, int enabled)
{
    if (view)
    {
        view->stage_wheel_axes = enabled;
    }
}


/* EN: Stop at a reversal so the editor can clamp each run independently.
 * RU: Остановиться на развороте, чтобы ограничивать каждую серию отдельно. */
static int wheel_axis_continues(double value, double next)
{
    if (next > 0)
    {
        return value >= 0 && value <= DBL_MAX - next;
    }
    return next == 0 || (value <= 0 && value >= -DBL_MAX - next);
}


/* EN/RU: See window.h. / См. window.h. */
size_t fvm_desktop_window_source_wheel(FVM_DesktopWindow *view, double *horizontal, double *vertical)
{
    const FVM_DesktopEvent *current = view ? view->stage_wheel : NULL;
    if (!current)
    {
        return 0;
    }
    view->stage_wheel = NULL;
    *horizontal = current->wheel_cross;
    *vertical = current->wheel_delta;
    while (view->event_count && view->stage_wheel_folded < view->stage_wheel_remaining)
    {
        const FVM_DesktopEvent *next = view->pending_events + view->event_head;
        if (next->kind != FVM_DESKTOP_EVENT_WHEEL || next->x != current->x || next->y != current->y ||
            next->state.down[FVM_KEY_CONTROL] != current->state.down[FVM_KEY_CONTROL] ||
            next->state.down[FVM_KEY_SHIFT] != current->state.down[FVM_KEY_SHIFT] ||
            (next->wheel_cross == 0) != (current->wheel_cross == 0) ||
            !wheel_axis_continues(*horizontal, next->wheel_cross) || !wheel_axis_continues(*vertical, next->wheel_delta))
        {
            break;
        }
        *horizontal += next->wheel_cross;
        *vertical += next->wheel_delta;
        view->event_head = (view->event_head + 1U) % FVM_DESKTOP_PENDING_EVENTS;
        --view->event_count;
        ++view->stage_wheel_folded;
    }
    return 1 + view->stage_wheel_folded;
}


static FVM_Result present_sdl(const FVM_RasterSurface *, void *);
#include "sdl_window_model.inc"


/* Create a fixed logical stage and an independently resizable OS window. */
FVM_DesktopWindow *fvm_desktop_window_open(const char *title, unsigned int width, unsigned int height)
{
    return fvm_desktop_window_open_models(title, width, height, FVM_STAGE3D_CPU);
}


/* [GC:] EN/RU: Contract/Договор — window_model.h. */
FVM_DesktopWindow *fvm_desktop_window_open_models(const char *title, unsigned width, unsigned height, int policy)
{
    FVM_DesktopWindow *view;
    view = (FVM_DesktopWindow *)calloc(1, sizeof(*view));
    if (!view)
    {
        SDL_SetError("FlashVM window allocation failed");
        return 0;
    }
    view->cursor_initial = FVM_DESKTOP_CURSOR_UNSET;
    view->cursor_applied = FVM_DESKTOP_CURSOR_UNSET;
    SDL_SetMainReady();
    /* Keep embedding-host synthesis hints intact. Event identity filters below
     * suppress mouse/touch duplicates locally without changing global SDL policy. */
    /* Acquire each reference separately so a failed video initialization releases
     * the timer acquired here without touching any embedding host ownership. */
    if (SDL_InitSubSystem(SDL_INIT_TIMER) != 0)
    {
        fvm_desktop_window_close(view);
        return 0;
    }
    view->subsystems |= SDL_INIT_TIMER;
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
    {
        fvm_desktop_window_close(view);
        return 0;
    }
    view->subsystems |= SDL_INIT_VIDEO;
    view->cursor_initial = SDL_ShowCursor(SDL_QUERY);
    if (view->cursor_initial < 0)
    {
        SDL_Log("FlashVM cursor query: %s", SDL_GetError());
        fvm_desktop_window_close(view);
        return 0;
    }
    view->cursor_applied = view->cursor_initial;
    view->logical_width = width;
    view->logical_height = height;
    view->input.keyboard.struct_size = sizeof(view->input.keyboard);
    open_models(view, title, policy);
    if (!view->renderer)
    {
        view->window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
            (int)width, (int)height, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
        if (view->window)
        {
            view->renderer = SDL_CreateRenderer(view->window, -1, 0);
        }
    }
    if (view->renderer)
    {
        if (SDL_RenderSetLogicalSize(view->renderer, (int)width, (int)height) == 0)
        {
            view->texture = SDL_CreateTexture(
                view->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, (int)width, (int)height);
        }
    }
    if (!view->window || !view->renderer || !view->texture)
    { /* Keep SDL's diagnostic visible before destroying objects or quitting the subsystem. */
        SDL_Log("FlashVM window initialization: %s", SDL_GetError());
        fvm_desktop_window_close(view);
        return 0;
    }
#if defined(_WIN32) && defined(SDL_VIDEO_DRIVER_WINDOWS)
    attach_stage_caption(view);
#endif
    if (SDL_SetTextureBlendMode(view->texture, SDL_BLENDMODE_NONE) != 0)
    {
        SDL_Log("FlashVM texture blend mode: %s", SDL_GetError());
        fvm_desktop_window_close(view);
        return 0;
    }
    view->cursor_inside = SDL_GetMouseFocus() == view->window;
    cursor_shape_open(&view->cursor_shape);
    return view;
}


/* Own scheduling resources without a video driver, cursor change or event subscription. */
FVM_DesktopWindow *fvm_desktop_window_open_offscreen(unsigned int width, unsigned int height)
{
    FVM_DesktopWindow *view;
    if (!width || !height || width > FVM_DESKTOP_MAX_PIXELS || height > FVM_DESKTOP_MAX_PIXELS)
    {
        SDL_SetError("FlashVM offscreen stage extent is invalid");
        return 0;
    }
    view = (FVM_DesktopWindow *)calloc(1, sizeof(*view));
    if (!view)
    {
        SDL_SetError("FlashVM offscreen adapter allocation failed");
        return 0;
    }
    view->offscreen = 1;
    view->cursor_initial = view->cursor_applied = FVM_DESKTOP_CURSOR_UNSET;
    view->logical_width = width;
    view->logical_height = height;
    view->input.keyboard.struct_size = sizeof(view->input.keyboard);
    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_TIMER) != 0)
    {
        fvm_desktop_window_close(view);
        return 0;
    }
    view->subsystems = SDL_INIT_TIMER;
    return view;
}


#include "sdl_window_fullscreen.inc"
#include "sdl_window_stage.inc"


/* EN: Present the uploaded texture in the current viewport, clearing unused pixels.
 * RU: Показать загруженную текстуру в текущей области и очистить свободное пространство. */
static int draw_texture(FVM_DesktopWindow *view)
{
    if (SDL_SetRenderDrawColor(view->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE) != 0)
    {
        return 0;
    }
    if (SDL_RenderClear(view->renderer) != 0)
    {
        return 0;
    }
    if ((view->classic_stage ? draw_classic_stage(view) : SDL_RenderCopy(view->renderer, view->texture, 0, 0)) != 0)
    {
        return 0;
    }
    if (view->model_visible &&
        (SDL_RenderCopyEx(view->renderer, view->model_shown, NULL, &view->model_dest,
             0.0, NULL, SDL_FLIP_VERTICAL) != 0 ||
         SDL_RenderCopy(view->renderer, view->model_front, NULL, NULL) != 0))
    {
        return 0;
    }
    SDL_RenderPresent(view->renderer);
    return 1;
}


/* Recreate invalid device storage from our native snapshot, publishing only after
 * creation, blend setup and upload all succeed. No movie/VM execution is entered. */
static int restore_texture(FVM_DesktopWindow *view)
{
    SDL_Texture *replacement = SDL_CreateTexture(view->renderer,
                                                 SDL_PIXELFORMAT_RGBA32,
                                                 SDL_TEXTUREACCESS_STREAMING,
                                                 (int)view->logical_width,
                                                 (int)view->logical_height);
    if (!replacement)
    {
        return 0;
    }
    if (SDL_SetTextureBlendMode(replacement, SDL_BLENDMODE_NONE) != 0 ||
        (view->ready &&
         SDL_UpdateTexture(replacement, 0, view->last_frame, (int)(view->logical_width * FVM_DESKTOP_RGBA_BYTES)) != 0))
    {
        SDL_DestroyTexture(replacement);
        return 0;
    }
    SDL_DestroyTexture(view->texture);
    view->texture = replacement;
    view->texture_invalid = 0;
    return 1;
}


/* An event-triggered draw failure is a host error, never a request to quit. */
static void repaint_texture(FVM_DesktopWindow *view)
{
    if (view->background)
    {
        return;
    }
    if (view->texture_invalid && !restore_texture(view))
    {
        view->event_error = FVM_ERROR;
        return;
    }
    if (view->ready && !draw_texture(view))
    {
        view->event_error = FVM_ERROR;
    }
}


/* Consume a validated frame using the SDL-owned texture on the main thread. */
static FVM_Result present_sdl(const FVM_RasterSurface *surface, void *userdata)
{
    FVM_DesktopWindow *view = (FVM_DesktopWindow *)userdata;
    size_t row_bytes, frame_bytes;
    unsigned int row;
    unsigned char *snapshot;
    if (surface->width != view->logical_width || surface->height != view->logical_height || surface->stride > INT_MAX)
    {
        SDL_SetError("FlashVM frame does not match the texture extent or pitch");
        return FVM_INVALID_ARGUMENT;
    }
    /* Offscreen delivery borrows the completed raster; the observer owns any desired copy. */
    if (view->offscreen)
    {
        return FVM_OK;
    }
    /* fvm_host_present already bounds dimensions and source extent. Keep a packed
     * native copy so an SDL device reset cannot depend on expired caller memory. */
    row_bytes = (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES;
    frame_bytes = row_bytes * surface->height;
    if (view->last_frame_size != frame_bytes)
    {
        snapshot = (unsigned char *)malloc(frame_bytes);
        if (!snapshot)
        {
            SDL_SetError("FlashVM retained frame allocation failed");
            return FVM_OUT_OF_MEMORY;
        }
        free(view->last_frame);
        view->last_frame = snapshot;
        view->last_frame_size = frame_bytes;
    }
    if (view->texture_invalid && !restore_texture(view))
    {
        return FVM_ERROR;
    }
    if (SDL_UpdateTexture(view->texture, 0, surface->pixels, (int)surface->stride) != 0)
    {
        return FVM_ERROR;
    }
    for (row = 0; row < surface->height; ++row)
    {
        memcpy(view->last_frame + row * row_bytes, surface->pixels + row * surface->stride, row_bytes);
    }
    view->ready = 1;
    return draw_texture(view) ? FVM_OK : FVM_ERROR;
}


/* Share the bounded frame contract with non-SDL hosts; retain no source storage. */
int fvm_desktop_window_present(FVM_DesktopWindow *view, const FVM_RasterSurface *surface, size_t byte_count)
{
    if (!view)
    {
        return 0;
    }
    view->model_visible = 0;
    if (fvm_host_present(surface, byte_count, present_sdl, view) == FVM_OK)
    {
        return 1;
    }
    if (!SDL_GetError()[0])
    {
        SDL_SetError("FlashVM frame presentation failed");
    }
    return 0;
}


/* Find the changed vertical extent of a narrow band in the retained texture. */
static SDL_Rect changed_band(const FVM_RasterSurface *surface, const FVM_DesktopWindow *view,
                             int x, int width)
{
    const size_t pitch = (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES;
    const size_t start = (size_t)x * FVM_DESKTOP_RGBA_BYTES;
    const size_t bytes = (size_t)width * FVM_DESKTOP_RGBA_BYTES;
    int top = 0;
    int bottom = (int)surface->height;
    SDL_Rect rect;
    while (top < bottom && !memcmp(surface->pixels + top * surface->stride + start,
                                  view->last_frame + top * pitch + start, bytes))
    {
        ++top;
    }
    while (bottom > top && !memcmp(surface->pixels + (bottom - 1) * surface->stride + start,
                                 view->last_frame + (bottom - 1) * pitch + start, bytes))
    {
        --bottom;
    }
    rect.x = x;
    rect.y = top;
    rect.w = width;
    rect.h = bottom - top;
    return rect;
}


/* Update retained pixels only when the corresponding SDL upload succeeds. */
static int upload_band(FVM_DesktopWindow *view, const FVM_RasterSurface *surface, const SDL_Rect *rect,
                       int copy)
{
    const size_t pitch = (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES;
    const size_t x = (size_t)rect->x * FVM_DESKTOP_RGBA_BYTES;
    const unsigned char *source = surface->pixels + rect->y * surface->stride + x;
    int row;
    if (SDL_UpdateTexture(view->texture, rect, source, (int)surface->stride) != 0)
    {
        view->texture_invalid = 1;
        return 0;
    }
    for (row = rect->y; copy && row < rect->y + rect->h; ++row)
    {
        memcpy(view->last_frame + row * pitch + x, surface->pixels + row * surface->stride + x,
               (size_t)rect->w * FVM_DESKTOP_RGBA_BYTES);
    }
    return 1;
}


typedef struct
{
    FVM_DesktopWindow *view;
    unsigned char *previous;
    int exchange;
} CameraPresentation;


static FVM_Result present_sdl_delta(const FVM_RasterSurface *surface, void *userdata)
{
    CameraPresentation *camera = userdata;
    FVM_DesktopWindow *view = camera->view;
    const int exchange = camera->exchange && surface->stride == (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES;
    const int width = (int)surface->width;
    SDL_Rect pending = {0, 0, 0, 0};
    int changed = 0;
    int x;
    if (view->offscreen || !view->ready || view->texture_invalid ||
        surface->width != view->logical_width || surface->height != view->logical_height ||
        surface->stride > INT_MAX)
    {
        return present_sdl(surface, view);
    }
    for (x = 0; x < width; x += 64)
    {
        const SDL_Rect band = changed_band(surface, view, x, width - x < 64 ? width - x : 64);
        if (pending.h && band.h && pending.x + pending.w == x &&
            pending.y == band.y && pending.h == band.h)
        {
            pending.w += band.w;
            continue;
        }
        if (pending.h)
        {
            if (!upload_band(view, surface, &pending, !exchange))
            {
                return FVM_ERROR;
            }
            changed = 1;
        }
        pending = band;
    }
    if (pending.h)
    {
        if (!upload_band(view, surface, &pending, !exchange))
        {
            return FVM_ERROR;
        }
        changed = 1;
    }
    if (changed && !draw_texture(view))
    {
        view->texture_invalid = 1;
        return FVM_ERROR;
    }
    if (changed && exchange)
    {
        camera->previous = view->last_frame;
        view->last_frame = surface->pixels;
    }
    return FVM_OK;
}


int fvm_desktop_window_present_delta(FVM_DesktopWindow *view, FVM_RasterSurface *surface, size_t byte_count,
                                     int exchange)
{
    CameraPresentation camera;
    if (view && view->model_visible)
    {
        return fvm_desktop_window_present(view, surface, byte_count);
    }
    camera.view = view;
    camera.previous = NULL;
    camera.exchange = exchange;
    if (!view || fvm_host_present(surface, byte_count, present_sdl_delta, &camera) != FVM_OK)
    {
        return 0;
    }
    if (camera.previous)
    {
        surface->pixels = camera.previous;
    }
    return 1;
}


/* EN/RU: See window.h. / См. window.h. */
int fvm_desktop_window_present_region(FVM_DesktopWindow *view, const FVM_RasterSurface *surface, const int edges[4])
{
    SDL_Rect rect;
    size_t x_bytes, width_bytes, pitch;
    int row;
    if (!view || !view->ready || !surface || !surface->pixels || !edges ||
        surface->width != view->logical_width || surface->height != view->logical_height ||
        surface->stride < (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES || surface->stride > INT_MAX ||
        edges[0] < 0 || edges[1] < 0 || edges[2] < edges[0] || edges[3] < edges[1] ||
        (unsigned)edges[2] > surface->width || (unsigned)edges[3] > surface->height)
    {
        return 0;
    }
    rect.x = edges[0];
    rect.y = edges[1];
    rect.w = edges[2] - rect.x;
    rect.h = edges[3] - rect.y;
    if (!rect.w || !rect.h)
    {
        return 1;
    }
    if (view->texture_invalid && !restore_texture(view))
    {
        return 0;
    }
    pitch = (size_t)surface->width * FVM_DESKTOP_RGBA_BYTES;
    x_bytes = (size_t)rect.x * FVM_DESKTOP_RGBA_BYTES;
    width_bytes = (size_t)rect.w * FVM_DESKTOP_RGBA_BYTES;
    for (row = rect.y; row < edges[3]; ++row)
    {
        if (memcmp(surface->pixels + row * surface->stride + x_bytes,
            view->last_frame + row * pitch + x_bytes, width_bytes))
        {
            break;
        }
    }
    if (row == edges[3])
    {
        return 1;
    }
    rect.y = row;
    rect.h = edges[3] - row;
    while (rect.h > 1)
    {
        row = rect.y + rect.h - 1;
        if (memcmp(surface->pixels + row * surface->stride + x_bytes,
            view->last_frame + row * pitch + x_bytes, width_bytes))
        {
            break;
        }
        --rect.h;
    }
    if (!upload_band(view, surface, &rect, 1))
    {
        return 0;
    }
    if (!draw_texture(view))
    {
        view->texture_invalid = 1;
        return 0;
    }
    return 1;
}


/* EN: Make room by replacing one adjacent motion sample with its successor.
 * The owner retains button, key and resize transitions and the final ink time.
 * RU: Освободить место, заменив один отсчёт движения следующим. Переходы кнопок,
 * клавиш и размера, а также последний отсчёт мазка сохраняются. */
static int compact_motion(FVM_DesktopWindow *view)
{
    size_t i;
    for (i = 1; i < view->event_count; ++i)
    {
        size_t j;
        size_t slot = (view->event_head + i - 1) % FVM_DESKTOP_PENDING_EVENTS;
        size_t next = (slot + 1) % FVM_DESKTOP_PENDING_EVENTS;
        const FVM_DesktopEvent *first = &view->pending_events[slot];
        const FVM_DesktopEvent *second = &view->pending_events[next];
        if (first->kind != FVM_DESKTOP_EVENT_MOUSE || second->kind != first->kind ||
            first->mouse_type != FVM_MOUSE_EVENT_MOVE || second->mouse_type != first->mouse_type ||
            first->code != second->code)
        {
            continue;
        }
        for (j = i; j < view->event_count; ++j)
        {
            view->pending_events[slot] = view->pending_events[next];
            slot = next;
            next = (next + 1) % FVM_DESKTOP_PENDING_EVENTS;
        }
        --view->event_count;
        return 1;
    }
    return 0;
}


/* Queue one copied event in shared key/pointer order; overflow is latched until close. */
static FVM_DesktopEvent *
queue_input(FVM_DesktopWindow *view, unsigned int kind, FVM_MouseEventType mouse_type, int pressed, double wheel_delta)
{
    size_t slot;
    FVM_DesktopEvent *queued;
    if (view->event_error != FVM_OK)
    {
        return NULL;
    }
    if (view->event_count == FVM_DESKTOP_PENDING_EVENTS && !compact_motion(view))
    {
        view->event_error = FVM_ERROR;
        return NULL;
    }
    slot = (view->event_head + view->event_count) % FVM_DESKTOP_PENDING_EVENTS;
    queued = view->pending_events + slot;
    queued->kind = kind;
    queued->from_touch = 0;
    queued->mouse_type = mouse_type;
    queued->state = view->input.keyboard;
    queued->pressed = pressed;
    queued->wheel_delta = wheel_delta;
    queued->wheel_cross = 0;
    queued->x = view->input.x;
    queued->y = view->input.y;
    queued->code = 0;
    queued->time_ms = 0;
    queued->text[0] = '\0';
    queued->extended_composition = NULL;
    ++view->event_count;
    ++view->input_serial;
    return queued;
}


#include "sdl_text_composition.inc"


/* EN: Queue a pointer transition, source and SDL time on the window owner. Keep
 * separate primary moves for distinct milliseconds even in one poll batch.
 * RU: Поставить событие, источник и время SDL в очередь владельца окна. Хранить движения
 * основной кнопки из разных миллисекунд раздельно внутри одного опроса. */
static void queue_pointer(FVM_DesktopWindow *view, FVM_MouseEventType type, unsigned int button, Uint32 time_ms,
    int from_touch)
{
    FVM_DesktopEvent *event;
    if (type == FVM_MOUSE_EVENT_MOVE)
    {
        const int coalesce = view->direct_input || view->drag_motion ||
            (view->preview_hover && !button && !view->input.buttons);
        if (!button && (view->direct_input || view->drag_motion))
        {
            return;
        }
        if (coalesce && view->event_count)
        {
            size_t last = (view->event_head + view->event_count - 1) % FVM_DESKTOP_PENDING_EVENTS;
            event = view->pending_events + last;
            if (event->kind == FVM_DESKTOP_EVENT_MOUSE && event->mouse_type == type && event->code == button &&
                event->from_touch == from_touch &&
                (view->drag_motion || button != FVM_DESKTOP_BUTTON_LEFT || event->time_ms == time_ms))
            {
                event->x = view->input.x;
                event->y = view->input.y;
                event->time_ms = time_ms;
                ++view->input_serial;
                return;
            }
        }
    }
    if (type == FVM_MOUSE_EVENT_UP && button == FVM_DESKTOP_BUTTON_LEFT)
    {
        view->drag_motion = 0;
    }
    event = queue_input(view, FVM_DESKTOP_EVENT_MOUSE, type, 0, 0);
    if (event)
    {
        event->code = button;
        event->time_ms = time_ms;
        event->from_touch = from_touch;
    }
}


/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_drag_motion(FVM_DesktopWindow *view, int enabled)
{
    view->drag_motion = enabled;
}


/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_preview_hover(FVM_DesktopWindow *view, int enabled)
{
    view->preview_hover = enabled;
}


/* EN: Acquire or release this window's SDL text-input ownership on the host thread.
 * RU: Получить или отпустить принадлежащий окну текстовый ввод в потоке хоста. */
static void window_text_input(FVM_DesktopWindow *view, int enabled)
{
#ifdef FVM_DESKTOP_FILE_CHOOSER
    if (view->prompt)
    {
        return;
    }
#endif
    if (enabled && !SDL_IsTextInputActive())
    {
        SDL_StartTextInput();
        view->started_text = 1;
    }
    else if (!enabled && view->started_text)
    {
        SDL_StopTextInput();
        view->started_text = 0;
    }
}


/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_host_input(FVM_DesktopWindow *view, int enabled)
{
    if (view && view->guest_input_blocked)
    {
        enabled = 0;
    }
    if (!view || !view->window || view->direct_input == enabled)
    {
        return;
    }
    window_text_input(view, enabled);
    if (view->touch_active)
    {
        view->input.buttons &= ~FVM_DESKTOP_BUTTON_LEFT;
        view->touch_active = 0;
    }
    memset(&view->touch, 0, sizeof(view->touch));
    view->direct_input = enabled;
    view->drag_motion = 0;
    reset_pending_input(view);
    ++view->event_epoch;
}


/* EN/RU: See window.h. / См. window.h. */
int fvm_desktop_window_has_input(const FVM_DesktopWindow *view)
{
    return view && view->direct_input && view->event_count != 0;
}


/* EN/RU: See window.h. / См. window.h. */
int fvm_desktop_window_take_input(FVM_DesktopWindow *view, unsigned kind, FVM_DesktopHostEvent *out)
{
    const FVM_DesktopEvent *event;
    if (!view || !view->direct_input || !view->event_count)
    {
        return 0;
    }
    event = view->pending_events + view->event_head;
    if (kind && kind != event->kind)
    {
        return 0;
    }
    out->kind = event->kind;
    out->code = event->code;
    out->phase = event->kind == FVM_DESKTOP_EVENT_MOUSE ? (int)event->mouse_type : event->pressed;
    out->x = event->x;
    out->y = event->y;
    out->wheel = event->wheel_delta;
    out->control = event->state.down[FVM_KEY_CONTROL];
    out->time_ms = event->time_ms;
    out->from_touch = event->from_touch;
    memcpy(out->text, event->text, sizeof(out->text));
    view->event_head = (view->event_head + 1) % FVM_DESKTOP_PENDING_EVENTS;
    --view->event_count;
    return 1;
}


/* EN/RU: See window.h. / См. window.h. */
double fvm_desktop_window_coalesce_wheel(FVM_DesktopWindow *view, const FVM_DesktopHostEvent *event)
{
    double delta = event->wheel;
    const int forward = delta > 0;
    while (view->event_count)
    {
        const FVM_DesktopEvent *next = view->pending_events + view->event_head;
        if (next->kind != FVM_DESKTOP_EVENT_WHEEL || next->x != event->x || next->y != event->y ||
            next->state.down[FVM_KEY_CONTROL] != event->control || (next->wheel_delta > 0) != forward ||
            (forward ? delta > DBL_MAX - next->wheel_delta : delta < -DBL_MAX - next->wheel_delta))
        {
            break;
        }
        delta += next->wheel_delta;
        view->event_head = (view->event_head + 1U) % FVM_DESKTOP_PENDING_EVENTS;
        --view->event_count;
    }
    return delta;
}


/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_window_latest_motion(FVM_DesktopWindow *view, FVM_DesktopHostEvent *event, double x, double y)
{
    int direction_x = (event->x > x) - (event->x < x);
    int direction_y = (event->y > y) - (event->y < y);
    while (view->event_count)
    {
        const FVM_DesktopEvent *next = view->pending_events + view->event_head;
        int next_x = (next->x > event->x) - (next->x < event->x);
        int next_y = (next->y > event->y) - (next->y < event->y);
        if (next->kind != FVM_DESKTOP_EVENT_MOUSE || next->mouse_type != FVM_MOUSE_EVENT_MOVE ||
            next->code != event->code || direction_x * next_x < 0 || direction_y * next_y < 0)
        {
            break;
        }
        /* Keep the turning point for a press that moved past its tap threshold. */
        direction_x = next_x ? next_x : direction_x;
        direction_y = next_y ? next_y : direction_y;
        fvm_desktop_window_take_input(view, FVM_DESKTOP_EVENT_MOUSE, event);
    }
}


/* EN/RU: See window.h. / См. window.h. */
unsigned long fvm_desktop_window_input_serial(const FVM_DesktopWindow *view)
{
    return view ? view->input_serial : 0;
}

#include "sdl_window_resize.inc"
#include "sdl_touch_input.inc"


/* SDL's logical-size event filter already maps normalized touches into the logical viewport. */
static void touch_input(FVM_DesktopWindow *view, const SDL_TouchFingerEvent *event)
{
    FVM_MouseEventType type;
    int width = (int)view->logical_width, height = (int)view->logical_height;
    /* Older supported SDK headers do not define mouse-to-finger synthesis identities. */
#ifdef SDL_MOUSE_TOUCHID
    if (event->touchId == SDL_MOUSE_TOUCHID)
    {
        return;
    }
#endif
    if (view->min_width || view->classic_stage)
    {
        SDL_GetWindowSize(view->window, &width, &height);
    }
    if (width <= 0 || height <= 0 ||
        !(event->x >= 0 && event->x <= 1 && event->y >= 0 && event->y <= 1))
    {
        view->event_error = FVM_INVALID_ARGUMENT;
        return;
    }
    if (view->direct_input || view->stage_shortcuts)
    {
        direct_touch(view, event, width, height);
        return;
    }
    if (event->type == SDL_FINGERDOWN)
    {
        if (view->touch_active || (view->input.buttons & FVM_DESKTOP_BUTTON_LEFT))
        {
            return;
        }
        type = FVM_MOUSE_EVENT_DOWN;
    }
    else
    {
        if (!view->touch_active || view->touch_device != event->touchId || view->touch_finger != event->fingerId)
        {
            return;
        }
        type = event->type == SDL_FINGERUP ? FVM_MOUSE_EVENT_UP : FVM_MOUSE_EVENT_MOVE;
    }
    view->input.x = (double)event->x * width;
    view->input.y = (double)event->y * height;
    if (type == FVM_MOUSE_EVENT_DOWN)
    {
        view->touch_device = event->touchId;
        view->touch_finger = event->fingerId;
        view->touch_active = 1;
        view->input.buttons |= FVM_DESKTOP_BUTTON_LEFT;
        ++view->input.clicks;
    }
    else if (type == FVM_MOUSE_EVENT_UP)
    {
        view->touch_active = 0;
        view->input.buttons &= ~FVM_DESKTOP_BUTTON_LEFT;
    }
    queue_pointer(view, type, FVM_DESKTOP_BUTTON_LEFT, event->timestamp, 1);
}


/* Native key/mouse/window events are scoped to our SDL window. ID zero remains
 * accepted for synthetic/unassigned events used by explicit embedding fixtures. */
static int belongs_to_window(FVM_DesktopWindow *view, const SDL_Event *event)
{
    Uint32 id = 0;
    switch (event->type)
    {
#if SDL_VERSION_ATLEAST(2, 0, 12)
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP:
        id = event->tfinger.windowID;
        break;
#endif
    case SDL_WINDOWEVENT:
        id = event->window.windowID;
        break;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        id = event->key.windowID;
        break;
    case SDL_TEXTINPUT:
        id = event->text.windowID;
        break;
    case SDL_TEXTEDITING:
        id = event->edit.windowID;
        break;
#if SDL_VERSION_ATLEAST(2, 0, 22)
    case SDL_TEXTEDITING_EXT:
        id = event->editExt.windowID;
        break;
#endif
    case SDL_MOUSEWHEEL:
        id = event->wheel.windowID;
        break;
    case SDL_MOUSEMOTION:
        id = event->motion.windowID;
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        id = event->button.windowID;
        break;
    default:
        break;
    }
    return !id || id == SDL_GetWindowID(view->window);
}


/* Return the SDL-global cursor to its host baseline outside movie ownership. */
static void release_cursor(FVM_DesktopWindow *view)
{
    cursor_shape_release(&view->cursor_shape);
    if (view->cursor_applied == view->cursor_initial)
    {
        return;
    }
    if (SDL_ShowCursor(view->cursor_initial) < 0)
    {
        view->event_error = FVM_ERROR;
    }
    else
    {
        view->cursor_applied = view->cursor_initial;
    }
}


#include "sdl_window_input_route.inc"

#ifdef FVM_DESKTOP_DVI1_PROVIDER
#include "sdl_window_dvi1.inc"
#endif


/* Handle OS events without advancing the VM. Expose/resize can repaint during a slow frame. */
static int handle_event(FVM_DesktopWindow *view, const SDL_Event *event)
{
#ifdef FVM_DESKTOP_FILE_CHOOSER
    /* EN: Consume private input before the main stage can observe it.
     * RU: Забрать события диалога до передачи на основную сцену. */
    if (view->prompt && fvm_file_window_event(view->prompt, event))
    {
        return 1;
    }
#endif
#if SDL_VERSION_ATLEAST(2, 0, 22)
    if (event->type == SDL_TEXTEDITING_EXT)
    {
        if (!view->guest_input_blocked && belongs_to_window(view, event) && accepts_composition(view))
        {
            queue_composition(view, NULL, event->editExt.text);
        }
        else
        {
            SDL_free(event->editExt.text);
        }
        return 1;
    }
#endif
    if (!belongs_to_window(view, event))
    {
        return 1;
    }
#ifdef FVM_DESKTOP_DVI1_PROVIDER
    feed_dvi1(view, event);
#endif
    if (event->type == SDL_QUIT || (event->type == SDL_WINDOWEVENT && event->window.event == SDL_WINDOWEVENT_CLOSE))
    {
        if (!view->guest_input_blocked && (view->direct_input || view->stage_close))
        {
            queue_input(view, FVM_DESKTOP_EVENT_CLOSE, FVM_MOUSE_EVENT_MOVE, 0, 0);
            return 1;
        }
        return 0;
    }
    if (view->guest_input_blocked && (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP ||
        event->type == SDL_TEXTINPUT || event->type == SDL_TEXTEDITING ||
        event->type == SDL_MOUSEMOTION || event->type == SDL_MOUSEBUTTONDOWN ||
        event->type == SDL_MOUSEBUTTONUP || event->type == SDL_MOUSEWHEEL ||
        event->type == SDL_FINGERDOWN || event->type == SDL_FINGERMOTION || event->type == SDL_FINGERUP))
    {
        return 1;
    }
    if (event->type == SDL_WINDOWEVENT)
    {
        if (event->window.event == SDL_WINDOWEVENT_ENTER)
        {
            view->cursor_inside = 1;
        }
        if (event->window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
        {
            view->text_unfocused = 0;
            view->cursor_inside = SDL_GetMouseFocus() == view->window;
        }
        if (event->window.event == SDL_WINDOWEVENT_FOCUS_LOST)
        {
            view->text_unfocused = 1;
        }
        if (event->window.event == SDL_WINDOWEVENT_LEAVE || event->window.event == SDL_WINDOWEVENT_FOCUS_LOST)
        {
            view->cursor_inside = 0;
            release_cursor(view);
        }
    }
    if (event->type == SDL_RENDER_DEVICE_RESET)
    {
        close_models(view);
        view->texture_invalid = 1;
        repaint_texture(view);
        return 1;
    }
    if (event->type == SDL_RENDER_TARGETS_RESET)
    { /* Streaming textures survive a target reset; only redraw the window. */
        repaint_texture(view);
        return 1;
    }
    if (event->type == SDL_APP_WILLENTERBACKGROUND || event->type == SDL_APP_DIDENTERBACKGROUND)
    {
        view->background = 1;
        view->cursor_inside = 0;
        release_cursor(view);
    }
    if (event->type == SDL_APP_DIDENTERFOREGROUND)
    {
        view->background = 0;
        view->cursor_inside = SDL_GetMouseFocus() == view->window;
        repaint_texture(view);
    }
    if (event->type == SDL_APP_WILLENTERBACKGROUND || event->type == SDL_APP_DIDENTERBACKGROUND ||
        (event->type == SDL_WINDOWEVENT && event->window.event == SDL_WINDOWEVENT_FOCUS_LOST))
    {
        view->input.left = view->input.right = view->input.up = view->input.down = 0;
        view->input.space = view->input.key_down = 0;
        view->input.buttons = 0;
        view->touch_active = 0;
        view->drag_motion = 0;
        memset(&view->touch, 0, sizeof(view->touch));
        memset(&view->input.keyboard, 0, sizeof(view->input.keyboard));
        view->input.keyboard.struct_size = sizeof(view->input.keyboard);
        if (view->direct_input && !view->guest_input_blocked)
        {
            queue_input(view, FVM_DESKTOP_EVENT_FOCUS, FVM_MOUSE_EVENT_MOVE, 0, 0);
        }
        else
        {
            reset_pending_input(view);
        }
        ++view->event_epoch;
    }
    /* Suppress stale physical transitions until DIDENTERFOREGROUND. Lifecycle,
     * device and close events above remain serviced during suspension. */
    if (view->background)
    {
        return 1;
    }
    if (view->stage_fullscreen_native && (SDL_GetWindowFlags(view->window) & SDL_WINDOW_FULLSCREEN) &&
        (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP || event->type == SDL_TEXTINPUT))
    {
        if (event->type == SDL_KEYDOWN &&
            (event->key.keysym.sym == SDLK_ESCAPE || event->key.keysym.sym == SDLK_AC_BACK))
        {
            if (SDL_SetWindowFullscreen(view->window, 0) == 0)
            {
                view->stage_fullscreen_native = 0;
            }
            return 1;
        }
        if (event->type == SDL_TEXTINPUT || !fullscreen_navigation_key(fvm_desktop_key_code(event->key.keysym.sym)))
        {
            return 1;
        }
    }
    if (event->type == SDL_KEYDOWN && ((!view->direct_input && !view->stage_shortcuts &&
                                    event->key.keysym.sym == SDLK_ESCAPE) ||
                                    event->key.keysym.sym == SDLK_AC_BACK))
    {
        return 0;
    }
    if (event->type == SDL_TEXTEDITING)
    {
        if (accepts_composition(view))
        {
            queue_composition(view, event->edit.text, NULL);
        }
        return 1;
    }
    if (event->type == SDL_TEXTINPUT && (view->direct_input || !view->text_unfocused))
    {
        FVM_DesktopEvent *queued = queue_input(view, FVM_DESKTOP_EVENT_TEXT, FVM_MOUSE_EVENT_MOVE, 0, 0);
        if (queued)
        {
            memcpy(queued->text, event->text.text, sizeof(queued->text) - 1);
            queued->text[sizeof(queued->text) - 1] = '\0';
        }
    }
    if (view->direct_input && !view->guest_input_blocked && event->type == SDL_WINDOWEVENT && event->window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
    {
        queue_input(view, FVM_DESKTOP_EVENT_FOCUS, FVM_MOUSE_EVENT_MOVE, 1, 0);
    }
    if (view->min_width && event->type == SDL_WINDOWEVENT && event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
    {
        if (view->direct_input)
        {
            queue_resize(view, event->window.data1, event->window.data2);
        }
        else
        {
            ++view->input_serial;
        }
    }
    if (event->type == SDL_MOUSEWHEEL)
    {
        double delta = event->wheel.y;
        double cross = view->stage_wheel_axes ? event->wheel.x : 0;
        if (event->wheel.which == SDL_TOUCH_MOUSEID || view->touch_active)
        {
            return 1;
        }
#if SDL_VERSION_ATLEAST(2, 0, 18)
        delta = event->wheel.preciseY;
        cross = view->stage_wheel_axes ? event->wheel.preciseX : 0;
#endif
        if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
        {
            delta = -delta;
            cross = -cross;
        }
        delta *= FVM_DESKTOP_WHEEL_LINES_PER_UNIT;
        cross *= FVM_DESKTOP_WHEEL_LINES_PER_UNIT;
        if (!(delta >= -DBL_MAX && delta <= DBL_MAX && cross >= -DBL_MAX && cross <= DBL_MAX))
        {
            view->event_error = FVM_ERROR;
        }
        else if (delta != 0 || cross != 0)
        {
            FVM_DesktopEvent *queued;
#if SDL_VERSION_ATLEAST(2, 26, 0)
            /* EN: SDL 2.30.1 began mapping the wheel position in its renderer watcher.
             * Check the linked SDL version before projecting a raw position.
             * RU: С SDL 2.30.1 отрисовщик сам пересчитывает координаты колеса.
             * Проверить версию загруженной SDL перед пересчётом исходных координат. */
            float logical_x = (float)event->wheel.mouseX;
            float logical_y = (float)event->wheel.mouseY;
            if (event->wheel.windowID && !view->min_width)
            {
                SDL_version version;
                SDL_GetVersion(&version);
                if (SDL_VERSIONNUM(version.major, version.minor, version.patch) < SDL_VERSIONNUM(2, 30, 1))
                {
                    SDL_RenderWindowToLogical(
                        view->renderer, event->wheel.mouseX, event->wheel.mouseY, &logical_x, &logical_y);
                }
            }
            view->input.x = logical_x;
            view->input.y = logical_y;
#endif
            queued = queue_input(view, FVM_DESKTOP_EVENT_WHEEL, FVM_MOUSE_EVENT_MOVE, 0, delta);
            if (queued)
            {
                queued->wheel_cross = cross;
            }
        }
        return 1;
    }
    if (event->type == SDL_MOUSEMOTION)
    {
        if (event->motion.which == SDL_TOUCH_MOUSEID || view->touch_active)
        {
            return 1;
        }
        view->input.x = event->motion.x;
        view->input.y = event->motion.y;
        queue_pointer(view, FVM_MOUSE_EVENT_MOVE,
            view->input.buttons & FVM_DESKTOP_BUTTON_MIDDLE ? FVM_DESKTOP_BUTTON_MIDDLE :
                view->input.buttons & FVM_DESKTOP_BUTTON_LEFT, event->motion.timestamp, 0);
    }
    if (event->type == SDL_MOUSEBUTTONDOWN || event->type == SDL_MOUSEBUTTONUP)
    {
        unsigned int bit;
        const unsigned int previous_buttons = view->input.buttons;
        if (event->button.which == SDL_TOUCH_MOUSEID || view->touch_active)
        {
            return 1;
        }
        bit = event->button.button == SDL_BUTTON_LEFT     ? FVM_DESKTOP_BUTTON_LEFT
              : event->button.button == SDL_BUTTON_MIDDLE ? FVM_DESKTOP_BUTTON_MIDDLE
              : event->button.button == SDL_BUTTON_RIGHT  ? FVM_DESKTOP_BUTTON_RIGHT
                                                          : 0;
        if (!route_button_allowed(view, bit, event->type == SDL_MOUSEBUTTONDOWN))
        {
            return 1;
        }
        view->input.x = event->button.x;
        view->input.y = event->button.y;
        if (event->type == SDL_MOUSEBUTTONDOWN)
        {
            view->input.buttons |= bit;
            ++view->input.clicks;
        }
        else
        {
            view->input.buttons &= ~bit;
        }
        if (bit == FVM_DESKTOP_BUTTON_LEFT || bit == FVM_DESKTOP_BUTTON_MIDDLE ||
            (view->direct_input && (bit == FVM_DESKTOP_BUTTON_MIDDLE || bit == FVM_DESKTOP_BUTTON_RIGHT)) ||
            (!view->direct_input && view->stage_shortcuts && bit == FVM_DESKTOP_BUTTON_RIGHT && event->type == SDL_MOUSEBUTTONUP &&
             (previous_buttons & FVM_DESKTOP_BUTTON_RIGHT)))
        {
            queue_pointer(view, event->type == SDL_MOUSEBUTTONDOWN ? FVM_MOUSE_EVENT_DOWN : FVM_MOUSE_EVENT_UP,
                bit, event->button.timestamp, 0);
        }
    }
    if (event->type == SDL_FINGERDOWN || event->type == SDL_FINGERMOTION || event->type == SDL_FINGERUP)
    {
        touch_input(view, &event->tfinger);
    }
    if (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP)
    {
        SDL_Keycode key = event->key.keysym.sym;
        unsigned int virtual_key = fvm_desktop_key_code(key);
        int down = event->type == SDL_KEYDOWN;
        int code = key >= SDLK_a && key <= SDLK_z                  ? (int)(key - SDLK_a + 'A')
                   : key >= 0 && key < FVM_DESKTOP_KEY_ASCII_LIMIT ? (int)key
                                                                   : 0;
        if (!route_key_allowed(view, virtual_key, down, event->key.repeat))
        {
            return 1;
        }
        fvm_desktop_keyboard_event(&view->input.keyboard, &event->key);
        if (key == SDLK_LEFT)
        {
            view->input.left = down;
            code = FVM_DESKTOP_KEY_LEFT;
        }
        if (key == SDLK_UP)
        {
            view->input.up = down;
            code = FVM_DESKTOP_KEY_UP;
        }
        if (key == SDLK_RIGHT)
        {
            view->input.right = down;
            code = FVM_DESKTOP_KEY_RIGHT;
        }
        if (key == SDLK_DOWN)
        {
            view->input.down = down;
            code = FVM_DESKTOP_KEY_DOWN;
        }
        if (key == SDLK_SPACE)
        {
            view->input.space = down;
        }
        view->input.key_code = code;
        view->input.key_down = down;
        if (virtual_key)
        {
            FVM_DesktopEvent *queued = queue_input(view, FVM_DESKTOP_EVENT_KEY, FVM_MOUSE_EVENT_MOVE, down, 0);
            if (queued)
            {
                queued->code = virtual_key;
                if (view->direct_input &&
                    (virtual_key == FVM_KEY_SHIFT || virtual_key == FVM_KEY_CONTROL || virtual_key == FVM_KEY_ALT))
                {
                    queued->pressed = queued->state.down[virtual_key];
                }
            }
        }
        if (down && !event->key.repeat)
        {
            ++view->input.key_presses;
        }
    }
    if (view->ready && event->type == SDL_WINDOWEVENT &&
        (event->window.event == SDL_WINDOWEVENT_EXPOSED || event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED))
    {
        repaint_texture(view);
    }
    return 1;
}


#ifdef FVM_DESKTOP_FILE_CHOOSER
/* EN/RU: See window.h. / См. window.h. */
void fvm_desktop_attach_prompt(FVM_DesktopWindow *view, FVM_FileWindow *prompt)
{
    view->prompt = prompt;
}

#endif


/* Dispatch only the entry batch; callbacks may enqueue later work without an unbounded loop. */
FVM_Result fvm_desktop_window_pump_clip_input(
    FVM_DesktopWindow *view, FVM_Context *context, FVM_Object *root, double origin_x, double origin_y)
{
    size_t remaining;
    unsigned long epoch;
    FVM_Result result = FVM_OK;
    int composition_ended = 0;
    FVM_Affine world_to_event = {1, 0, 0, 1, 0, 0};
    if (!view || !context || view->pumping_events ||
        !(origin_x >= -DBL_MAX && origin_x <= DBL_MAX && origin_y >= -DBL_MAX && origin_y <= DBL_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (view->event_error != FVM_OK)
    {
        return view->event_error;
    }
    if (view->composition_reset)
    {
        result = cancel_composition(view, context);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (view->stage_fullscreen.cropped)
    {
        origin_x += view->stage_fullscreen.x;
        origin_y += view->stage_fullscreen.y;
    }
    if (view->classic_stage)
    {
        /* EN: SDL window events already use logical units.
         * RU: События окна SDL уже заданы в логических единицах. */
        result = fvm_host_stage_transform(&view->stage_layout, origin_x, origin_y,
            view->stage_window_width, view->stage_window_height,
            view->stage_window_width, view->stage_window_height, &world_to_event);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        world_to_event.x0 = -origin_x;
        world_to_event.y0 = -origin_y;
    }
    view->pumping_events = 1;
    remaining = view->event_count;
    epoch = view->event_epoch;
    while (remaining-- && view->event_count && epoch == view->event_epoch)
    {
        FVM_DesktopEvent event = view->pending_events[view->event_head];
        double world_x, world_y;
        view->event_head = (view->event_head + 1) % FVM_DESKTOP_PENDING_EVENTS;
        --view->event_count;
        if (event.kind == FVM_DESKTOP_EVENT_TEXT || event.kind == FVM_DESKTOP_EVENT_COMPOSITION)
        {
            result = root && !blocked_text_input(view) ?
                deliver_text_packet(view, context, &event, &composition_ended) : FVM_OK;
            SDL_free(event.extended_composition);
            if (result != FVM_OK)
            {
                break;
            }
            continue;
        }
        if (event.kind == FVM_DESKTOP_EVENT_CLOSE)
        {
            result = fvm_stage_request_close(context);
            if (result != FVM_OK)
            {
                break;
            }
            continue;
        }
        result = fvm_host_pointer_to_world(&world_to_event, event.x, event.y, &world_x, &world_y);
        if (result != FVM_OK)
        {
            break;
        }
        if (blocked_text_input(view) && event.kind == FVM_DESKTOP_EVENT_KEY && !fullscreen_navigation_key(event.code))
        {
            continue;
        }
        if (event.kind == FVM_DESKTOP_EVENT_KEY)
        {
            result = fvm_input_set_pointer(context, world_x, world_y);
            if (result == FVM_OK)
            {
                view->clipboard_key = view->stage_shortcuts && event.pressed && event.state.down[FVM_KEY_CONTROL]
                    ? event.code : 0;
                result = root ? fvm_input_dispatch_key_listeners(context, &event.state, event.pressed)
                              : fvm_input_dispatch_keyboard(context, &event.state, event.pressed);
                view->clipboard_key = 0;
            }
        }
        else if (event.kind == FVM_DESKTOP_EVENT_WHEEL)
        {
            view->stage_wheel = view->stage_wheel_axes ? &event : NULL;
            view->stage_wheel_remaining = remaining;
            view->stage_wheel_folded = 0;
            result = fvm_input_dispatch_mouse_wheel(context, event.wheel_delta, world_x, world_y);
            remaining -= view->stage_wheel_folded;
            view->stage_wheel = NULL;
        }
        else if (event.kind == FVM_DESKTOP_EVENT_TOUCH)
        {
            result = deliver_stage_touch(context, event.code, world_x, world_y);
            if (result != FVM_OK)
            {
                break;
            }
            continue;
        }
        else if (event.kind == FVM_DESKTOP_EVENT_MOUSE && event.code == FVM_DESKTOP_BUTTON_MIDDLE &&
            event.mouse_type != FVM_MOUSE_EVENT_MOVE)
        {
            result = fvm_input_dispatch_middle_pointer(context, event.mouse_type, world_x, world_y);
            if (result != FVM_OK)
                break;
            continue;
        }
        else if (event.kind == FVM_DESKTOP_EVENT_MOUSE && event.code == FVM_DESKTOP_BUTTON_RIGHT)
        {
            result = fvm_input_dispatch_secondary_click(context, world_x, world_y);
            if (result != FVM_OK)
            {
                break;
            }
            continue;
        }
        else
        {
            /* EN/RU: A primary release can authorize one visible clipboard command /
             * отпускание основной кнопки разрешает одну видимую команду буфера обмена. */
            view->clipboard_key = view->stage_shortcuts && event.kind == FVM_DESKTOP_EVENT_MOUSE &&
                event.code == FVM_DESKTOP_BUTTON_LEFT && event.mouse_type == FVM_MOUSE_EVENT_UP
                ? FVM_DESKTOP_CLIPBOARD_CLICK : 0;
            result = fvm_input_dispatch_mouse(context, event.mouse_type, world_x, world_y);
            view->clipboard_key = 0;
        }
        /* EN: An opted-in Stage already delivered the mouse event and updated
         * native text selection. Keyboard input still uses ClipActions.
         * RU: Подключённая Stage уже доставила событие мыши и обработала
         * выделение текста. Ввод с клавиатуры сохраняет ClipActions. */
        if (result == FVM_OK && root && event.kind != FVM_DESKTOP_EVENT_WHEEL && epoch == view->event_epoch &&
            (event.kind != FVM_DESKTOP_EVENT_MOUSE || !fvm_stage_pointer_input_enabled(context, root)))
        {
            unsigned long clip_event = event.kind == FVM_DESKTOP_EVENT_KEY
                                           ? (event.pressed ? FVM_CLIP_EVENT_KEY_DOWN : FVM_CLIP_EVENT_KEY_UP)
                                       : event.mouse_type == FVM_MOUSE_EVENT_MOVE ? FVM_CLIP_EVENT_MOUSE_MOVE
                                       : event.mouse_type == FVM_MOUSE_EVENT_DOWN ? FVM_CLIP_EVENT_MOUSE_DOWN
                                                                                  : FVM_CLIP_EVENT_MOUSE_UP;
            result = fvm_movieclip_dispatch_input(context, root, clip_event);
            if (result == FVM_OK && event.kind == FVM_DESKTOP_EVENT_KEY && event.pressed && epoch == view->event_epoch)
            {
                unsigned int key_code = FVM_CLIP_KEY_NONE;
                /* Translate the queued event, not state possibly changed by a previous handler. */
                result = fvm_input_clip_key_code(&event.state, event.pressed, &key_code);
                if (result == FVM_OK && key_code != FVM_CLIP_KEY_NONE)
                {
                    result = fvm_movieclip_dispatch_key_press(context, root, key_code);
                }
            }
        }
        if (result != FVM_OK)
        {
            break;
        }
    }
    if (result == FVM_OK && composition_ended)
    {
        result = cancel_composition(view, context);
    }
    if (!view->direct_input && result == FVM_OK)
    {
        int editable = 0;
        if (root && !view->background && !view->text_unfocused)
        {
            result = fvm_input_accepts_text(context, &editable);
        }
        if (result == FVM_OK)
        {
            window_text_input(view, editable);
            if (!editable && view->composition_active)
            {
                result = cancel_composition(view, context);
            }
        }
    }
    view->pumping_events = 0;
    return result == FVM_OK ? view->event_error : result;
}


/* Keep existing hosts on namespace-only delivery unless they explicitly supply a pinned scene root.
 */
FVM_Result
fvm_desktop_window_pump_input(FVM_DesktopWindow *view, FVM_Context *context, double origin_x, double origin_y)
{
    return fvm_desktop_window_pump_clip_input(view, context, 0, origin_x, origin_y);
}


/* Preserve the earlier internal entrypoint for zero-origin hosts, delivering the shared FIFO. */
FVM_Result fvm_desktop_window_pump_keyboard(FVM_DesktopWindow *view, FVM_Context *context)
{
    return fvm_desktop_window_pump_input(view, context, 0, 0);
}


/* SDL_WaitEventTimeout removes an event: inspect it instead of accidentally losing close. */
int fvm_desktop_window_events(FVM_DesktopWindow *view, int timeout_ms)
{
    SDL_Event event;
    unsigned int handled = 0;
    if (!view)
    {
        return 0;
    }
    if (view->offscreen)
    { /* Scheduling still waits in real time, but never pumps or removes host events. */
        if (timeout_ms > 0)
        {
            SDL_Delay((Uint32)timeout_ms);
        }
        return 1;
    }
    while (handled < FVM_DESKTOP_EVENT_BATCH &&
           (!view->direct_input || view->event_count < FVM_DESKTOP_PENDING_EVENTS) && SDL_PollEvent(&event))
    {
        ++handled;
        if (!handle_event(view, &event))
        {
            return 0;
        }
    }
    if (handled == FVM_DESKTOP_EVENT_BATCH ||
        (view->direct_input && view->event_count == FVM_DESKTOP_PENDING_EVENTS))
    {
        return 1; /* Yield to input delivery/timers/GC; do not block behind queued records. */
    }
    timeout_ms = cursor_shape_wait(&view->cursor_shape, timeout_ms, SDL_GetTicks());
    if (timeout_ms > 0 && SDL_WaitEventTimeout(&event, timeout_ms))
    {
        return handle_event(view, &event);
    }
    return 1;
}

/* EN: Leave ordinary SDL events queued until the owner has room. Collect only
 * out-of-band wakes while the FIFO is full. A short wait lets the
 * caller service transport and timers even when no input can be admitted.
 * RU: Оставить обычные события в SDL, пока очередь владельца заполнена.
 * Забрать только сигнал пробуждения. Короткое ожидание позволяет
 * обслуживать транспорт и таймеры, пока ввод приостановлен. */
static int wait_with_full_input(FVM_DesktopWindow *view, int timeout_ms, unsigned wake_type, int *woke)
{
    SDL_Event event;
    int ready;
    SDL_PumpEvents();
    ready = SDL_PeepEvents(&event, 1, SDL_GETEVENT, wake_type, wake_type);
    if (ready < 0)
    {
        view->event_error = FVM_ERROR;
        return 0;
    }
    *woke = ready == 1;
    if (!*woke && timeout_ms != 0)
    {
        SDL_Delay(1);
    }
    return 1;
}


/* EN/RU: See window.h. / См. window.h. */
int fvm_desktop_window_wait(FVM_DesktopWindow *view, int timeout_ms, unsigned wake_type, int *woke)
{
    SDL_Event event;
    unsigned handled = 0;
    *woke = 0;
    if (view->direct_input && view->event_count == FVM_DESKTOP_PENDING_EVENTS)
    {
        return wait_with_full_input(view, timeout_ms, wake_type, woke);
    }
    timeout_ms = cursor_shape_wait(&view->cursor_shape, timeout_ms, SDL_GetTicks());
    SDL_ClearError();
    if (!SDL_WaitEventTimeout(&event, timeout_ms))
    {
        if (*SDL_GetError())
        {
            view->event_error = FVM_ERROR;
            return 0;
        }
        return 1;
    }
    do
    {
        if (event.type == wake_type)
        {
            *woke = 1;
        }
        else if (!handle_event(view, &event))
        {
            return 0;
        }
    }
    while (++handled < FVM_DESKTOP_EVENT_BATCH &&
           (!view->direct_input || view->event_count < FVM_DESKTOP_PENDING_EVENTS) &&
           SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_FIRSTEVENT, SDL_LASTEVENT) == 1);
    return 1;
}


/* EN/RU: See window.h; no cursor query from the VM. / См. window.h. */
static FVM_Result cursor_declare(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_Result declared = fvm_input_set_cursor_native(context,
        !view->offscreen && view->cursor_shape.native_supported);
    return declared == FVM_OK ? fvm_input_set_cursor_persistent(context, !view->offscreen &&
        cursor_shape_available(&view->cursor_shape)) : declared;
}


/* EN: Explicit bind starts a new animation timeline, including context reuse.
 * RU: Явное связывание начинает новую шкалу анимации, в том числе при смене контекста. */
FVM_Result fvm_desktop_window_bind_cursor(FVM_DesktopWindow *view, FVM_Context *context)
{
    if (!view || !context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    view->cursor_shape.animation_revision = 0;
    return cursor_declare(view, context);
}


/* EN/RU: See window.h. / См. window.h. */
FVM_Result fvm_desktop_window_sync_cursor(FVM_DesktopWindow *view, FVM_Context *context)
{
    FVM_CursorState state;
    int visible, focused;
    FVM_Result result;
    if (!view || !context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    state.struct_size = sizeof(state);
    result = fvm_input_get_cursor_state(context, &state);
    if (result != FVM_OK)
    {
        return result;
    }
    if (view->offscreen)
    {
        return cursor_declare(view, context);
    }
    focused = !view->background && view->cursor_inside && SDL_GetMouseFocus() == view->window;
    if (focused && state.kind == FVM_CURSOR_AUTO && cursor_shape_available(&view->cursor_shape))
    {
        double x, y;
        result = fvm_input_get_pointer(context, &x, &y);
        if (result == FVM_OK)
        {
            result = fvm_input_resolve_cursor(context, x, y, &state.kind);
        }
        if (result != FVM_OK)
        {
            cursor_shape_release(&view->cursor_shape);
            return result;
        }
    }
    if (state.kind == FVM_CURSOR_CUSTOM)
    {
        cursor_shape_custom(&view->cursor_shape, context, focused, SDL_GetTicks());
    }
    else
    {
        cursor_shape_sync(&view->cursor_shape, state.kind, focused);
    }
    result = cursor_declare(view, context);
    if (result != FVM_OK)
    {
        return result;
    }
    visible = state.visible;
    if (view->background || !view->cursor_inside)
    {
        visible = view->cursor_initial;
    }
    if (visible == view->cursor_applied)
    {
        return FVM_OK;
    }
    if (SDL_ShowCursor(visible ? SDL_ENABLE : SDL_DISABLE) < 0)
    {
        view->event_error = FVM_ERROR;
        return FVM_ERROR;
    }
    view->cursor_applied = visible;
    return FVM_OK;
}


/* Read persistent input/presentation failure separately from normal window close. */
FVM_Result fvm_desktop_window_status(FVM_DesktopWindow *view)
{
    return view ? view->event_error : FVM_INVALID_ARGUMENT;
}


/* Copy host state before publishing it into the rooted script-visible HostInput object. */
void fvm_desktop_window_input(FVM_DesktopWindow *view, FVM_DesktopInput *out)
{
    *out = view->input;
    if (view->classic_stage)
    {
        out->x = (out->x - view->stage_layout.x) / view->stage_layout.scale_x;
        out->y = (out->y - view->stage_layout.y) / view->stage_layout.scale_y;
    }
}


/* Android lifecycle is a real pause, not a hidden offscreen timeline loop. */
int fvm_desktop_window_active(FVM_DesktopWindow *view)
{
    return !view->background;
}


/* SDL counters are monotonic and keep scheduling independent of adjustable wall-clock dates. */
double fvm_desktop_now(void)
{
    return (double)SDL_GetPerformanceCounter() * FVM_DESKTOP_MILLISECONDS / (double)SDL_GetPerformanceFrequency();
}


/* Borrow the current SDL error string for immediate reporting only. */
const char *fvm_desktop_window_error(void)
{
    return SDL_GetError();
}


/* Safe reverse-order cleanup also handles partially initialized windows. */
void fvm_desktop_window_close(FVM_DesktopWindow *view)
{
    if (!view)
    {
        return;
    }
#ifdef FVM_DESKTOP_DVI1_PROVIDER
    fvm_desktop_window_dvi1(view, NULL, 0, 0);
#endif
    fvm_desktop_window_host_input(view, 0);
    window_text_input(view, 0);
    reset_pending_input(view);
    close_models(view);
    cursor_shape_close(&view->cursor_shape);
    if (view->cursor_initial != FVM_DESKTOP_CURSOR_UNSET)
    {
        SDL_ShowCursor(view->cursor_initial); /* Best effort; close has no error return. */
    }
    free(view->last_frame);
    if (view->texture)
    {
        SDL_DestroyTexture(view->texture);
    }
    if (view->renderer)
    {
        SDL_DestroyRenderer(view->renderer);
    }
#if defined(_WIN32) && defined(SDL_VIDEO_DRIVER_WINDOWS)
    detach_stage_caption(view);
#endif
    if (view->window)
    {
        SDL_DestroyWindow(view->window);
    }
    /* Release only this view's references, after every native object is gone.
     * SDL_Quit would also tear down unrelated host windows/audio/events. */
    SDL_QuitSubSystem(view->subsystems);
    free(view);
}
