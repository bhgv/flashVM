/* Copyright (c) 2026 bhgv
 * EN: Run a copied SWF in a private runtime and publish independent image frames.
 * RU: Проигрывать копию SWF в отдельной VM и выдавать независимые изображения кадров.
 */
#include "player_preview.h"
#include "player_preview_bytes.hpp"
#include "../standard/bitmap_state.hpp"
#include "../gc/background/background.h"
#include "flashvm/avm1.h"
#include "flashvm/clip_actions.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/gc_roots.h"
#include "flashvm/mouse.h"
#include "flashvm/stage.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "flashvm/timers.h"
#include "flashvm/userdata.h"
#include <cmath>
#include <cstring>
#include <new>
#include <zlib.h>

extern "C" {
#include "managed_values.h"
}

#define PREVIEW_STAGE_PIXELS (1024U * 1024U)     /* Bound the live surface and copied display frames. */
#define PREVIEW_INSTRUCTIONS 500000UL           /* Charged work allowed for one guest operation. */
#define PREVIEW_RGBA_BYTES 4U                   /* Straight red, green, blue and alpha channels. */
#define PREVIEW_TRACE_BYTES 2048U               /* UTF-8 tail of the guest's output. */

namespace
{


/* [GC:] EN: Own the guest runtime and all render buffers on the paired window's
 * thread. The guest root is owned by context; the editor only receives copies.
 * RU: Владеть отдельной VM и буферами в потоке окна. Корень живёт в context;
 * редактор получает только копии. */
struct Preview
{
    FVM_Runtime *runtime;                       /* Owned runtime without the editor's services. */
    FVM_Context *context;                       /* Owned guest heap; NULL before use/after close. */
    FVM_Object *root;                           /* Borrowed timeline root of context. */
    FVM_RasterSurface surface;                  /* Geometry and a pointer into pixels during paint. */
    FVM_Affine viewport;                        /* Stage-origin translation in pixels. */
    fvm_detail::vector<unsigned char> pixels;   /* Scratch RGBA for the current tick. */
    fvm_detail::vector<unsigned char> previous; /* Exact last raster, for suppressing unchanged frames. */
    char trace[PREVIEW_TRACE_BYTES];             /* Counted guest output. */
    size_t trace_size;                          /* Initialized output bytes. */
    bool trace_dirty;                           /* Output changed since the last owner read. */


    /* EN: Prepare an empty holder safe to release after partial startup.
     * RU: Подготовить пустого владельца, безопасного при частичном запуске. */
    Preview() : runtime(0), context(0), root(0), trace_size(0), trace_dirty(false)
    {
        std::memset(&surface, 0, sizeof(surface));
        std::memset(&viewport, 0, sizeof(viewport));
    }


    /* EN: Retire guest resources without touching any editor-heap objects.
     * RU: Освободить ресурсы ролика без обращения к объектам редактора. */
    void close()
    {
        fvm_context_destroy(context);
        fvm_runtime_destroy(runtime);
        context = 0;
        runtime = 0;
        root = 0;
        pixels = fvm_detail::vector<unsigned char>();
        previous = fvm_detail::vector<unsigned char>();
    }


    /* EN/RU: Retire an open guest. / Освободить открытый ролик. */
    ~Preview()
    {
        close();
    }
};


/* EN: Drop whole UTF-8 scalars when keeping only the tail of a guest message.
 * RU: Удалять целые символы UTF-8 при сохранении хвоста сообщения гостя. */
size_t trace_start(const char *text, size_t size, size_t first)
{
    while (first < size && ((unsigned char)text[first] & 0xc0U) == 0x80U)
    {
        ++first;
    }
    return first;
}


/* EN: Copy one Trace action to the guest's bounded native log before its string expires.
 * RU: Скопировать строку Trace в ограниченный журнал до освобождения строки гостя. */
FVM_Result collect_trace(FVM_Context *, FVM_Object *, unsigned count, const FVM_Value *args,
    FVM_Value *, void *state)
{
    Preview &preview = *static_cast<Preview *>(state);
    if (count == 1 && args->type == FVM_VALUE_STRING)
    {
        const size_t size = fvm_value_string_size(args);
        const size_t limit = sizeof(preview.trace) - 1;
        const size_t first = trace_start(args->string, size, size > limit ? size - limit : 0);
        const size_t used = size - first;
        if (preview.trace_size + used > limit)
        {
            const size_t drop = trace_start(preview.trace, preview.trace_size, preview.trace_size + used - limit);
            preview.trace_size -= drop;
            std::memmove(preview.trace, preview.trace + drop, preview.trace_size);
        }
        std::memcpy(preview.trace + preview.trace_size, args->string + first, used);
        preview.trace_size += used;
        preview.trace[preview.trace_size++] = '\n';
        preview.trace_dirty = true;
    }
    return FVM_OK;
}


/* [GC:] EN: Publish a copy of the pending UTF-8 output in the editor heap.
 * RU: Опубликовать копию вывода UTF-8 в куче редактора. */
FVM_Result publish_trace(Preview &preview, FVM_Context *owner, FVM_Object *handle)
{
    if (!preview.trace_dirty)
    {
        return FVM_OK;
    }
    FVM_Value output;
    const FVM_Result ready = fvm_styxrpc_return_text(owner, preview.trace, preview.trace_size, &output);
    if (ready != FVM_OK)
    {
        return ready;
    }
    const FVM_Result result = fvm_object_set(owner, handle, "output", &output);
    preview.trace_dirty = result != FVM_OK;
    return result;
}


/* [GC:] EN: Release the exact holder collected with its AS handle.
 * RU: Освободить владельца, собранного вместе с дескриптором AS. */
void release(void *state)
{
    delete static_cast<Preview *>(state);
}


/* EN: Decode the editor's counted lowercase hex snapshot with one allocation.
 * RU: Восстановить снимок редактора из строчного hex за одно выделение памяти. */
bool decode(const FVM_Value &text, fvm_detail::vector<unsigned char> &out)
{
    const size_t size = fvm_value_string_size(&text);
    const size_t packed_limit = 8 + compressBound(FVM_PAIRED_MOVIE_BYTES - 8);
    if (text.type != FVM_VALUE_STRING || size < 16 || size % 2 || size / 2 > packed_limit)
    {
        return false;
    }
    out.resize(size / 2);
    for (size_t i = 0; i < size; ++i)
    {
        const char c = text.string[i];
        unsigned value = 16;
        if (c >= '0' && c <= '9')
        {
            value = (unsigned)(c - '0');
        }
        else if (c >= 'a' && c <= 'f')
        {
            value = (unsigned)(c - 'a') + 10;
        }
        if (value >= 16)
        {
            return false;
        }
        if (i % 2)
        {
            out[i / 2] |= (unsigned char)value;
        }
        else
        {
            out[i / 2] = (unsigned char)(value << 4);
        }
    }
    const uint32_t declared = (uint32_t)out[4] | (uint32_t)out[5] << 8 |
        (uint32_t)out[6] << 16 | (uint32_t)out[7] << 24;
    return declared <= FVM_PAIRED_MOVIE_BYTES &&
        (std::memcmp(out.begin(), "FWS", 3) == 0 || std::memcmp(out.begin(), "CWS", 3) == 0);
}


/* [GC:] EN: Copy only the requested dispatch mode into a guest with standard
 * AVM1. Prepare its root and finite stage before it can receive input or ticks.
 * RU: Перенести только режим исполнения в VM со стандартным AVM1.
 * Подготовить корень и ограниченную сцену до ввода и тактов. */
bool open_guest(Preview &preview, FVM_Context *owner, const FVM_Value &data)
{
    fvm_detail::vector<unsigned char> bytes;
    FVM_ExecutionOptions execution;
    FVM_Config config;
    FVM_SWFStageBounds bounds;
    execution.struct_size = sizeof(execution);
    bounds.struct_size = sizeof(bounds);
    if (!decode(data, bytes) || fvm_config_init(&config) != FVM_OK ||
        fvm_execution_get_options(owner, &execution) != FVM_OK)
    {
        return false;
    }
    config.instruction_limit = PREVIEW_INSTRUCTIONS;
    if (fvm_runtime_create(&config, &preview.runtime) != FVM_OK ||
        fvm_context_create(preview.runtime, &preview.context) != FVM_OK ||
        fvm_load_memory(preview.context, bytes.begin(), bytes.size()) != FVM_OK ||
        fvm_swf_stage_bounds(preview.context, &bounds) != FVM_OK)
    {
        return false;
    }
    const double width = std::ceil(((double)bounds.x_max - bounds.x_min) / FVM_SWF_TWIPS_PER_PIXEL);
    const double height = std::ceil(((double)bounds.y_max - bounds.y_min) / FVM_SWF_TWIPS_PER_PIXEL);
    if (width < 1 || height < 1 || width * height > PREVIEW_STAGE_PIXELS ||
        width > FVM_BITMAP_MAX_EXTENT || height > FVM_BITMAP_MAX_EXTENT)
    {
        return false;
    }
    preview.surface.width = (unsigned int)width;
    preview.surface.height = (unsigned int)height;
    preview.surface.stride = preview.surface.width * PREVIEW_RGBA_BYTES;
    preview.viewport.xx = 1;
    preview.viewport.yy = 1;
    preview.viewport.x0 = (0.0 - bounds.x_min) / FVM_SWF_TWIPS_PER_PIXEL;
    preview.viewport.y0 = (0.0 - bounds.y_min) / FVM_SWF_TWIPS_PER_PIXEL;
    return fvm_standard_install(preview.context) == FVM_OK &&
        fvm_avm1_set_trace_rooted(preview.context, collect_trace, &preview, 0) == FVM_OK &&
        fvm_execution_set_mode(preview.context, execution.mode, 0) == FVM_OK &&
        fvm_gc_string_mode(preview.context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_swf_root(preview.context, &preview.root) == FVM_OK;
}


/* [GC:] EN: Render the guest and update the handle only with a copied bitmap.
 * Already submitted editor renders may keep the previous bitmap live.
 * RU: Отрисовать гостя и опубликовать только копию BitmapData. Предыдущий
 * BitmapData может ещё использоваться начатой отрисовкой редактора. */
FVM_Result paint(Preview &preview, FVM_Context *owner, FVM_Object *handle)
{
    FVM_RasterColor background = {255, 255, 255, 255};
    FVM_Result result = fvm_stage_get_background(preview.context, &background);
    if (result != FVM_OK && result != FVM_NOT_FOUND)
    {
        return result;
    }
    const size_t bytes = preview.surface.stride * preview.surface.height;
    preview.pixels.resize(bytes);
    preview.surface.pixels = preview.pixels.begin();
    for (size_t i = 0; i < bytes; i += PREVIEW_RGBA_BYTES)
    {
        preview.pixels[i] = background.r;
        preview.pixels[i + 1] = background.g;
        preview.pixels[i + 2] = background.b;
        preview.pixels[i + 3] = background.a;
    }
    result = fvm_movieclip_render_view(preview.context, preview.root, &preview.surface, &preview.viewport);
    if (result != FVM_OK ||
        (preview.previous.size() == bytes &&
         std::memcmp(preview.previous.begin(), preview.pixels.begin(), bytes) == 0))
    {
        return result;
    }
    FVM_Value bitmap;
    result = fvm_bitmap_create_pixels(owner, preview.surface.width, preview.surface.height,
        false, preview.pixels, &bitmap);
    if (result == FVM_OK)
    {
        result = fvm_object_set(owner, handle, "image", &bitmap);
    }
    if (result == FVM_OK)
    {
        preview.previous.swap(preview.pixels);
        FVM_Value version;
        result = fvm_object_get(owner, handle, "revision", &version);
        if (result == FVM_OK)
        {
            fvm_value_number(&version, version.type == FVM_VALUE_NUMBER ? version.number + 1 : 1);
            result = fvm_object_set(owner, handle, "revision", &version);
        }
    }
    return result;
}


/* [GC:] EN: Run one timeline tick and due timers, then publish the frame
 * number and any changed raster. A guest failure reports false to the editor.
 * RU: Исполнить один такт и готовые таймеры, затем выдать номер кадра и
 * изменившееся изображение. Ошибка гостя возвращает редактору false. */
FVM_Result tick(FVM_Context *owner, FVM_Object *handle, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *state)
{
    Preview &preview = *static_cast<Preview *>(state);
    bool ok = false;
    if (!argc && preview.context)
    {
        try
        {
            unsigned int delivered;
            FVM_MovieClipPlaybackInfo playback;
            playback.struct_size = sizeof(playback);
            if (fvm_timers_poll(preview.context, &delivered) == FVM_OK &&
                fvm_movieclip_advance(preview.context, preview.root, 1) == FVM_OK &&
                fvm_movieclip_get_playback_info(preview.context, preview.root, &playback) == FVM_OK)
            {
                FVM_Value frame;
                fvm_value_number(&frame, playback.frame);
                ok = fvm_object_set(owner, handle, "frame", &frame) == FVM_OK &&
                    paint(preview, owner, handle) == FVM_OK &&
                    fvm_gc_background_step(preview.context, 0) == FVM_OK;
            }
        }
        catch (const std::bad_alloc &)
        {
            ok = false;
        }
    }
    fvm_value_boolean(out, publish_trace(preview, owner, handle) == FVM_OK && ok);
    return FVM_OK;
}


/* EN: Deliver a copied primary pointer transition in stage pixels to the guest.
 * Follow the standalone player's Mouse and MovieClip event order.
 * RU: Передать гостю событие основной кнопки в пикселях сцены. Сохранять
 * порядок событий Mouse и MovieClip самостоятельного плеера. */
FVM_Result pointer(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    Preview &preview = *static_cast<Preview *>(state);
    bool ok = false;
    if (preview.context && argc == 3 && args[0].type == FVM_VALUE_NUMBER &&
        args[1].type == FVM_VALUE_NUMBER && args[2].type == FVM_VALUE_NUMBER)
    {
        const double phase = args[0].number;
        if (phase == FVM_MOUSE_EVENT_MOVE || phase == FVM_MOUSE_EVENT_DOWN || phase == FVM_MOUSE_EVENT_UP)
        {
            const unsigned long event = phase == FVM_MOUSE_EVENT_MOVE ? FVM_CLIP_EVENT_MOUSE_MOVE :
                phase == FVM_MOUSE_EVENT_DOWN ? FVM_CLIP_EVENT_MOUSE_DOWN : FVM_CLIP_EVENT_MOUSE_UP;
            ok = fvm_input_dispatch_mouse(preview.context, (FVM_MouseEventType)phase,
                     args[1].number - preview.viewport.x0, args[2].number - preview.viewport.y0) == FVM_OK &&
                fvm_movieclip_dispatch_input(preview.context, preview.root, event) == FVM_OK;
        }
    }
    fvm_value_boolean(out, ok);
    return FVM_OK;
}


/* EN: Close this exact preview. A repeated close is harmless.
 * RU: Закрыть данный предпросмотр. Повторный вызов безопасен. */
FVM_Result close(FVM_Context *, FVM_Object *, unsigned argc, const FVM_Value *, FVM_Value *out, void *state)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    static_cast<Preview *>(state)->close();
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [GC:] EN: Construct one rooted handle from a copied FWS snapshot and adopt
 * the guest on success. Extracted methods retain the exact original handle.
 * RU: Создать удержанный дескриптор из копии FWS и при успехе передать ему
 * гостя. Извлечённые методы сохраняют исходный дескриптор. */
FVM_Result open(FVM_Context *owner, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (argc != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Preview *preview = new (std::nothrow) Preview;
    bool ready = false;
    try
    {
        ready = preview && open_guest(*preview, owner, args[0]);
    }
    catch (const std::bad_alloc &)
    {
        ready = false;
    }
    if (!ready)
    {
        delete preview;
        return FVM_OK;
    }
    FVM_GCRootScope *roots;
    FVM_Result result = fvm_gc_roots_begin(owner, &roots);
    if (result != FVM_OK)
    {
        delete preview;
        return result;
    }
    FVM_Value handle;
    fvm_value_undefined(&handle);
    result = fvm_object_create(owner, &handle.object);
    if (result == FVM_OK)
    {
        handle.type = FVM_VALUE_OBJECT;
        result = fvm_gc_roots_add(roots, &handle);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "tick", tick, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "pointer", pointer, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_define_method_rooted(owner, handle.object, "close", close, preview, handle.object);
    }
    if (result == FVM_OK)
    {
        result = fvm_userdata_attach(owner, handle.object, preview, release);
    }
    if (result == FVM_OK)
    {
        *out = handle;
    }
    else
    {
        delete preview;
    }
    fvm_gc_roots_end(roots);
    return result;
}
}


/* EN/RU: See player_preview_bytes.hpp. / См. player_preview_bytes.hpp. */
bool fvm_paired_preview_bytes(const FVM_Value &text, fvm_detail::vector<unsigned char> &bytes)
{
    return decode(text, bytes);
}


/* EN/RU: See player_preview.h. / См. player_preview.h. */
extern "C" FVM_Result fvm_paired_preview_install(FVM_Context *context, FVM_Object *input)
{
    FVM_Result result = fvm_object_define_method_rooted(context, input, "openMoviePreview", open, 0, 0);
    return result == FVM_OK ? fvm_paired_debug_movie_install(context, input) : result;
}
