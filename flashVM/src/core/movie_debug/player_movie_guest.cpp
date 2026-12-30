/* Copyright (c) 2026 bhgv
 * EN: Set up and render one ordinary FlashVM guest and copy presentation data.
 * RU: Подготавливать и отрисовывать штатную гостевую FlashVM и копировать данные вида.
 */
#include "player_movie_guest.hpp"
#include "flashvm/movie_preview.h"
#include "../../standard/async_worker.h"
#include "../../standard/text_state.hpp"
#include "../../render/movie_preview_layers.hpp"
#include "../../render/movie_raster_debug.hpp"
#include "../../../ports/monotonic_port.h"
#include "flashvm/async.h"
#include "flashvm/avm1.h"
#include "flashvm/clip_actions.h"
#include "flashvm/gc.h"
#include "flashvm/gc_roots.h"
#include "flashvm/stage.h"
#include "flashvm/standard.h"
#include "flashvm/standard_text.h"
#include "flashvm/swf.h"
#include "flashvm/timers.h"
#include <cmath>
#include <cstring>
#include <zlib.h>

extern "C" {
}

#define PREVIEW_STAGE_PIXELS (1024U * 1024U) /* Bound the guest's render surface. */
#define PREVIEW_INSTRUCTIONS 500000UL       /* Charged instructions per guest operation. */
#define PREVIEW_RGBA_BYTES 4U                /* Red, green, blue and alpha channels. */

namespace
{

/* EN: Borrow the optional layer cache for one viewport render and restore the context afterwards.
 * RU: Заимствовать необязательный кэш на время рисования и восстановить состояние контекста. */
class PreviewLayerScope
{
    FVM_Context &context_;          /* Owner-local renderer. */
    FVM_PreviewLayers *previous_;  /* Outer layer scope if rendering is reentrant. */

  public:

    /* EN: Enable the cache and record one monotonic presentation time.
     * RU: Включить кэш и записать одно монотонное время кадра. */
    PreviewLayerScope(FVM_Context &context, FVM_PreviewLayers *layers)
        : context_(context), previous_(context.preview_layers)
    {
        if (layers)
        {
            double now = 0;
            fvm_port_monotonic_ms(&now);
            fvm_preview_layers_begin(*layers, now);
        }
        context_.preview_layers = layers;
    }

    /* EN: Restore the enclosing render policy. / RU: Восстановить режим внешнего вызова. */
    ~PreviewLayerScope()
    {
        context_.preview_layers = previous_;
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
    PairedMovieGuest &preview = *static_cast<PairedMovieGuest *>(state);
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
        ++preview.trace_revision;
    }
    return FVM_OK;
}



}


/* EN: Leave an empty holder safe to close after partial startup.
 * RU: Оставить пустой объект, безопасный для закрытия после частичного запуска. */
PairedMovieView::PairedMovieView() : context(0), root(0), layers(0), moving(false)
{
    std::memset(&surface, 0, sizeof(surface));
    std::memset(&viewport, 0, sizeof(viewport));
}


/* EN: Retire any remaining detached images. / RU: Освободить оставшиеся независимые изображения. */
PairedMovieView::~PairedMovieView()
{
    fvm_preview_layers_destroy(layers);
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
void PairedMovieView::enable_layers()
{
    if (!layers && context)
    {
        layers = fvm_preview_layers_create(context->runtime->config.memory_limit_bytes);
    }
}


/* EN: Start an empty guest with a borrowed view and no runtime.
 * RU: Подготовить пустого гостя без собственной VM. */
PairedMovieGuest::PairedMovieGuest() : runtime(0), trace_size(0), trace_revision(0)
{
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
PairedMovieGuest::~PairedMovieGuest()
{
    close();
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
void PairedMovieGuest::close()
{
    fvm_preview_layers_destroy(layers);
    layers = 0;
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    context = 0;
    runtime = 0;
    root = 0;
    pixels = fvm_detail::vector<unsigned char>();
}


/* EN: Decode the editor's counted lowercase hex snapshot with one allocation.
 * RU: Восстановить снимок редактора из строчного hex за одно выделение памяти. */
bool fvm_paired_hex_bytes(const FVM_Value &text, size_t limit, fvm_detail::vector<unsigned char> &out)
{
    const size_t size = fvm_value_string_size(&text);
    if (text.type != FVM_VALUE_STRING || size % 2 || size / 2 > limit)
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
    return true;
}


/* EN/RU: See player_preview_bytes.hpp. / См. player_preview_bytes.hpp. */
bool fvm_paired_preview_bytes(const FVM_Value &text, fvm_detail::vector<unsigned char> &out)
{
    const size_t packed_limit = 8 + compressBound(FVM_PAIRED_MOVIE_BYTES - 8);
    if (!fvm_paired_hex_bytes(text, packed_limit, out) || out.size() < 8)
    {
        return false;
    }
    const uint32_t declared = (uint32_t)out[4] | (uint32_t)out[5] << 8 |
        (uint32_t)out[6] << 16 | (uint32_t)out[7] << 24;
    return declared <= FVM_PAIRED_MOVIE_BYTES &&
        (std::memcmp(out.begin(), "FWS", 3) == 0 || std::memcmp(out.begin(), "CWS", 3) == 0);
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
void PairedMovieFont::capture(const FVM_Context &owner)
{
    const fvm_detail::map<fvm_detail::string, FVM_FontSource *>::const_iterator source =
        owner.fonts.find(owner.default_font);
    if (source != owner.fonts.end())
    {
        name = owner.default_font;
        bytes = source->second->bytes;
        index = source->second->index;
    }
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
bool PairedMovieGuest::open(const fvm_detail::vector<unsigned char> &bytes, FVM_ExecutionMode mode,
    const PairedMovieFont &font)
{
    FVM_Config config;
    FVM_SWFStageBounds bounds;
    bounds.struct_size = sizeof(bounds);
    if (fvm_config_init(&config) != FVM_OK)
    {
        return false;
    }
    config.instruction_limit = PREVIEW_INSTRUCTIONS;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK ||
        fvm_load_memory(context, bytes.begin(), bytes.size()) != FVM_OK ||
        fvm_swf_stage_bounds(context, &bounds) != FVM_OK)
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
    surface.width = (unsigned int)width;
    surface.height = (unsigned int)height;
    surface.stride = surface.width * PREVIEW_RGBA_BYTES;
    viewport.xx = 1;
    viewport.yy = 1;
    viewport.x0 = (0.0 - bounds.x_min) / FVM_SWF_TWIPS_PER_PIXEL;
    viewport.y0 = (0.0 - bounds.y_min) / FVM_SWF_TWIPS_PER_PIXEL;
    FVM_AsyncWorkerSetup workers = {};
    workers.mode = mode;
    fvm_async_worker_setup(context, &workers);
    return fvm_standard_install(context) == FVM_OK &&
        (font.bytes.empty() ||
         fvm_standard_text_register_font(context, font.name.c_str(), font.bytes.begin(), font.bytes.size(),
             font.index) == FVM_OK) &&
        fvm_async_install(context) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, collect_trace, this, 0) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK;
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
FVM_Result PairedMovieGuest::advance()
{
    unsigned delivered;
    FVM_Result result = fvm_timers_poll(context, &delivered);
    return result == FVM_OK ? fvm_movieclip_advance(context, root, 1) : result;
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
bool PairedMovieGuest::pointer(FVM_MouseEventType phase, double x, double y)
{
    const unsigned long event = phase == FVM_MOUSE_EVENT_MOVE ? FVM_CLIP_EVENT_MOUSE_MOVE :
        phase == FVM_MOUSE_EVENT_DOWN ? FVM_CLIP_EVENT_MOUSE_DOWN : FVM_CLIP_EVENT_MOUSE_UP;
    return fvm_input_dispatch_mouse(context, phase, x - viewport.x0, y - viewport.y0) == FVM_OK &&
        fvm_movieclip_dispatch_input(context, root, event) == FVM_OK;
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
FVM_Result PairedMovieView::render()
{
    FVM_RasterColor background = {255, 255, 255, 255};
    FVM_Result result = fvm_stage_get_background(context, &background);
    if (result != FVM_OK && result != FVM_NOT_FOUND)
    {
        return result;
    }
    const size_t bytes = surface.stride * surface.height;
    pixels.resize(bytes);
    surface.pixels = pixels.begin();
    for (size_t i = 0; i < bytes; i += PREVIEW_RGBA_BYTES)
    {
        pixels[i] = background.r;
        pixels[i + 1] = background.g;
        pixels[i + 2] = background.b;
        pixels[i + 3] = background.a;
    }
    PreviewLayerScope preview(*context, layers);
    result = fvm_movieclip_render_view(context, root, &surface, &viewport);
    if (result != FVM_OK || context->redraw_outline)
    {
        fvm_preview_layers_discard(layers);
    }
    moving = fvm_preview_layers_finish(layers, background);
    return result;
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
FVM_Result PairedMovieView::sample(double fraction)
{
    pixels.resize(surface.stride * surface.height);
    surface.pixels = pixels.begin();
    return layers ? fvm_preview_layers_sample(*layers, surface, fraction) : FVM_NOT_FOUND;
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
FVM_Result PairedMovieView::capture_debug(FVM_RasterColor background, FVM_MovieRaster **out, bool track)
{
    PreviewLayerScope preview(*context, track ? layers : 0);
    const FVM_Result result = fvm_movie_raster_capture_debug(context, root, &viewport,
        surface.width, surface.height, background, out);
    if (!track || result != FVM_OK || context->redraw_outline)
    {
        reset_motion();
        return result;
    }
    moving = fvm_preview_layers_finish(layers, background);
    return result;
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
void PairedMovieView::reset_motion()
{
    fvm_preview_layers_discard(layers);
    moving = false;
}

/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
FVM_Result fvm_paired_movie_pixels(FVM_Context *owner, FVM_Object *handle,
    unsigned width, unsigned height, const fvm_detail::vector<unsigned char> &pixels)
{
    FVM_GCRootScope *roots;
    FVM_Result result = fvm_gc_roots_begin(owner, &roots);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value bitmap;
    fvm_value_undefined(&bitmap);
    result = fvm_gc_roots_add(roots, &bitmap);
    if (result == FVM_OK)
    {
        result = fvm_bitmap_create_pixels(owner, width, height, false, pixels, &bitmap);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(owner, handle, "image", &bitmap);
    }
    if (result == FVM_OK)
    {
        FVM_Value revision;
        result = fvm_object_get(owner, handle, "revision", &revision);
        if (result == FVM_OK)
        {
            fvm_value_number(&revision, revision.type == FVM_VALUE_NUMBER ? revision.number + 1 : 1);
            result = fvm_object_set(owner, handle, "revision", &revision);
        }
    }
    fvm_gc_roots_end(roots);
    return result;
}


/* EN/RU: See player_movie_guest.hpp. / См. player_movie_guest.hpp. */
FVM_Result fvm_paired_movie_text(FVM_Context *owner, FVM_Object *handle, const char *name,
    const char *bytes, size_t size)
{
    FVM_Value text;
    FVM_Result result = fvm_value_string_bytes(&text, bytes, size);
    return result == FVM_OK ? fvm_object_set(owner, handle, name, &text) : result;
}
