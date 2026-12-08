/* Copyright (c) 2026 bhgv
 * EN: Parse matched SWD data and share native source maps across debugger owners.
 * RU: Разбирать согласованные SWD и разделять нативные карты исходников между потоками.
 */
#include "flashvm/source_debug.h"
#include "../swf/decode.hpp"
#include "../avm1/action_codes.h"
#include "../swf/record_constants.h"
#include "crash_internal.hpp"
#include "source_debug_constants.h"
#include "source_origin.hpp"
#include "debug_condition.hpp"
#include <map>
#include <utility>
#include "source_debug_view.h"
#include "../../ports/channel_sync.h"
#include <climits>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>

#include "source_debug_records.inc"


/* EN: Immutable parsed map and synchronized conditions shared by one movie.
 * RU: Неизменяемая разобранная карта и синхронизированные условия одного ролика. */
struct FVM_DebugSourceData
{
    fvm_detail::vector<unsigned char> swf;               /* Canonical decompressed document bytes. */
    fvm_detail::map<unsigned long, size_t> module_index; /* Module IDs resolve without quadratic scans. */
    fvm_detail::vector<Module> modules;                  /* Embedded source files. */
    fvm_detail::vector<Line> lines;                      /* Offset-sorted immutable line records. */
    fvm_detail::vector<Register> registers;              /* Materialized register names and code positions. */
    typedef std::pair<unsigned long, unsigned long> Coordinate; /* Module ID and one-based source line. */
    typedef std::map<Coordinate, FVM_DebugCondition> Points; /* Active points, empty trees are unconditional. */
    Points points;                                      /* Protected by points_lock. */
    FVM_PortSync *points_lock;                          /* Does not guard any VM memory. */
    unsigned long image;                               /* Non-recycled identity within this runtime process. */
    size_t owners;                                     /* Protected by the port registry lock. */

    FVM_DebugSourceData() : points_lock(fvm_port_sync_create()), image(0), owners(1) {}
    ~FVM_DebugSourceData()
    {
        if (points_lock)
        {
            fvm_port_sync_destroy(points_lock);
        }
    }
};


/* EN: Keep only step policy local to each context and its activation chain.
 * RU: Хранить режим шага отдельно у каждого контекста и его кадров. */
struct FVM_DebugSymbols
{
    FVM_DebugSourceData &data; /* One owned reference. */
    LineStep step;             /* Never shared with another owner. */

    explicit FVM_DebugSymbols(FVM_DebugSourceData &source) : data(source) {}
};


/* EN: Assign an identity to canonical SWF bytes used for source mapping.
 * RU: Назначить идентификатор каноническим байтам SWF для привязки исходника. */
static unsigned long next_debug_image()
{
    static unsigned long last = 0; /* Written only under the port registry lock. */
    fvm_port_registry_lock();
    const unsigned long image = last == ULONG_MAX ? 0 : ++last;
    fvm_port_registry_unlock();
    return image;
}


/* EN: Compare complete canonical images. DebugID alone does not identify a build.
 * RU: Сравнить полные канонические образы. Одного DebugID для этого мало. */
static bool same_movie(const fvm_detail::vector<unsigned char> &a, const fvm_detail::vector<unsigned char> &b)
{
    return !a.empty() && a.size() == b.size() && !std::memcmp(a.begin(), b.begin(), a.size());
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
void fvm_debug_movie_replaced(FVM_Context *context)
{
    const FVM_DebugSymbols *symbols = context->crash.symbols;
    context->crash.swf_image = symbols && same_movie(symbols->data.swf, context->swf_bytes) ? symbols->data.image : 0;
}


/* EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
unsigned long fvm_debug_movie_image(FVM_Context *context, const fvm_detail::vector<unsigned char> &bytes)
{
    if (&bytes == &context->swf_bytes)
    {
        if (!context->crash.swf_image)
        {
            context->crash.swf_image = next_debug_image();
        }
        return context->crash.swf_image;
    }
    const FVM_DebugSymbols *symbols = context->crash.symbols;
    return symbols && same_movie(symbols->data.swf, bytes) ? symbols->data.image : 0;
}


/* [GC:] EN/RU: See source_origin.hpp. / См. source_origin.hpp. */
FVM_DebugOrigin fvm_debug_block_origin(const FVM_Context *context, const FVM_Value &code)
{
    FVM_DebugOrigin origin = {};
    if (context->crash.symbols && !context->crash.blocks.empty() && code.type == FVM_VALUE_STRING)
    {
        const fvm_detail::map<size_t, FVM_DebugOrigin>::const_iterator found =
            context->crash.blocks.find(reinterpret_cast<size_t>(code.string));
        if (found != context->crash.blocks.end())
        {
            origin = found->second;
        }
    }
    return origin;
}


/* EN: Retain native parsed data from the timeline or task registry.
 * RU: Удержать нативные данные шкалы либо записи реестра потоков. */
static void retain_source(FVM_DebugSourceData *data)
{
    fvm_port_registry_lock();
    ++data->owners;
    fvm_port_registry_unlock();
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" FVM_DebugSourceData *fvm_debug_retain_sources(const FVM_Context *context)
{
    FVM_DebugSourceData *data = context && context->crash.symbols ? &context->crash.symbols->data : 0;
    if (data)
    {
        retain_source(data);
    }
    return data;
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" void fvm_debug_release_sources(FVM_DebugSourceData *data)
{
    if (data)
    {
        fvm_port_registry_lock();
        const bool last = --data->owners == 0;
        fvm_port_registry_unlock();
        if (last)
        {
            delete data;
        }
    }
}


/* EN: Release one owner's policy and its native source reference.
 * RU: Освободить режим шага владельца и его ссылку на нативные исходники. */
void fvm_debug_symbols_destroy(FVM_DebugSymbols *symbols)
{
    if (symbols)
    {
        fvm_debug_release_sources(&symbols->data);
        delete symbols;
    }
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" FVM_Result fvm_debug_install_sources(FVM_Context *context, FVM_DebugSourceData *data)
{
    if (!data)
    {
        return FVM_OK;
    }
    FVM_DebugSymbols *symbols = new (std::nothrow) FVM_DebugSymbols(*data);
    if (!symbols)
    {
        return FVM_OUT_OF_MEMORY;
    }
    retain_source(data);
    fvm_debug_symbols_destroy(context->crash.symbols);
    context->crash.symbols = symbols;
    return FVM_OK;
}

namespace
{


#include "source_debug_parse.inc"


/* Find the nearest line at/before an absolute action offset within this body span. */
const Line *nearest(const FVM_DebugSourceData &s, size_t start, unsigned long offset)
{
    size_t low = 0, high = s.lines.size(), absolute = start + (size_t)offset;
    while (low < high)
    {
        size_t mid = low + (high - low) / 2;
        if (s.lines[mid].offset <= absolute)
        {
            low = mid + 1;
        }
        else
        {
            high = mid;
        }
    }
    if (!low || s.lines[low - 1].offset < start)
    {
        return 0;
    }
    return &s.lines[low - 1];
}


/* A cold bounded content lookup supports owned/copy-transported AVM1 bodies without name
 * collisions. */
FVM_Result find(const FVM_DebugSourceData &s,
                const void *raw,
                size_t size,
                unsigned long offset,
                const Line *&line,
                size_t &body_start,
                bool unique = false)
{
    if (!raw || !size || (size_t)offset >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (size > s.swf.size())
    {
        return FVM_NOT_FOUND;
    }
    const unsigned char *bytes = (const unsigned char *)raw;
    size_t at = 0, work = 0, matches = 0;
    line = 0;
    while (at <= s.swf.size() - size)
    {
        const void *hit = std::memchr(s.swf.begin() + at, bytes[0], s.swf.size() - size - at + 1);
        if (!hit)
        {
            break;
        }
        at = (const unsigned char *)hit - s.swf.begin();
        if (++matches > FVM_SWD_MAX_MATCHES || size > FVM_SWD_LOOKUP_WORK - work)
        {
            return FVM_UNSUPPORTED;
        }
        work += size;
        if (!std::memcmp(s.swf.begin() + at, raw, size))
        {
            const Line *candidate = nearest(s, at, offset);
            if (candidate)
            {
                if (line && unique && body_start != at)
                {
                    return FVM_NOT_FOUND;
                }
                if (line && (line->module != candidate->module || line->line != candidate->line))
                {
                    return FVM_NOT_FOUND;
                }
                line = candidate;
                body_start = at;
            }
        }
        ++at;
    }
    return line ? FVM_OK : FVM_NOT_FOUND;
}


/* EN: Select the exact action or declaration range carried by this frame.
 * RU: Выбрать точный диапазон действий или объявления, переданный кадру. */
const FVM_DebugOrigin *frame_origin(const FVM_CrashActivation &frame)
{
    if (frame.block_origin && frame.block_origin->image)
    {
        return frame.block_origin;
    }
    return frame.function && frame.function->origin.image ? &frame.function->origin : 0;
}


/* EN: Resolve an activation to its original image once. Validate bytes even
 * with a native hint, allowing the interpreter's synthetic trailing End.
 * RU: Однократно найти исходное положение кадра, проверяя байты даже с
 * нативной подсказкой. Допускается добавленная интерпретатором команда End. */
size_t live_origin(const FVM_DebugSourceData &data, const FVM_CrashActivation &frame)
{
    if (frame.source_origin != FVM_SWD_ORIGIN_PENDING)
    {
        return frame.source_origin;
    }
    frame.source_origin = FVM_SWD_ORIGIN_MISSING;
    const FVM_DebugOrigin *known = frame_origin(frame);
    if (known)
    {
        if (known->image == data.image && known->offset <= data.swf.size() &&
            known->size <= data.swf.size() - known->offset && known->size <= frame.source_size &&
            (known->size == frame.source_size ||
             (frame.source_size - known->size == 1 && frame.source[known->size] == FVM_AVM1_ACTION_END)) &&
            !std::memcmp(data.swf.begin() + known->offset, frame.source, known->size))
        {
            frame.source_origin = known->offset;
        }
        return frame.source_origin;
    }
    if (frame.source_size && frame.source_size <= data.swf.size())
    {
        const Line *last;
        size_t start;
        const unsigned long end = static_cast<unsigned long>(frame.source_size - 1);
        if (find(data, frame.source, frame.source_size, end, last, start, true) == FVM_OK)
        {
            frame.source_origin = start;
        }
    }
    return frame.source_origin;
}


/* EN: Resolve only locations within the activation's bytecode body.
 * RU: Сопоставлять только координаты в пределах байткода этого кадра. */
const Line *live_line(const FVM_DebugSourceData &data, const FVM_CrashActivation *frame, unsigned long offset)
{
    if (!frame || frame->external || offset >= frame->source_size)
    {
        return 0;
    }
    const size_t origin = live_origin(data, *frame);
    if (origin == FVM_SWD_ORIGIN_MISSING)
    {
        return 0;
    }
    const FVM_DebugOrigin *known = frame_origin(*frame);
    if (known && offset >= known->size)
    {
        return 0;
    }
    return nearest(data, origin, offset);
}
} // namespace


/* EN/RU: See crash_internal.hpp. / См. crash_internal.hpp. */
FVM_DebugOrigin fvm_debug_child_origin(FVM_Context *context, size_t offset, size_t size)
{
    FVM_DebugOrigin result = {};
    FVM_CrashActivation *frame = context->crash.active;
    if (context->crash.symbols && frame && !frame->external && offset <= frame->source_size &&
        size && size <= frame->source_size - offset)
    {
        const FVM_DebugSourceData &data = context->crash.symbols->data;
        const size_t origin = live_origin(data, *frame);
        if (origin != FVM_SWD_ORIGIN_MISSING && origin <= data.swf.size() &&
            offset <= data.swf.size() - origin && size <= data.swf.size() - origin - offset)
        {
            result.image = data.image;
            result.offset = origin + offset;
            result.size = size;
        }
    }
    return result;
}


#include "source_debug_points.inc"


/* Attach fully parsed, matching source metadata atomically; failed imports retain old symbols. */
extern "C" FVM_Result
fvm_debug_load_swd(FVM_Context *c, const void *swf, size_t swf_size, const void *swd, size_t swd_size)
{
    if (!c || c->destroying || c->gc_releasing || c->avm1_execution_depth || c->crash.active || c->crash.busy || !swf ||
        !swd || !swd_size || swd_size > FVM_SWD_MAX_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_DebugSourceData *s = 0;
    try
    {
        s = new FVM_DebugSourceData;
        if (!s->points_lock)
        {
            throw FVM_OUT_OF_MEMORY;
        }
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        FVM_Result result = fvm_swf_decode(swf, swf_size, FVM_SWF_DEFAULT_LIMIT, s->swf, &info);
        if (result != FVM_OK)
        {
            throw result;
        }
        parse(*s, swd, swd_size, debug_id(s->swf));
        index_basenames(*s);
        if (same_movie(c->swf_bytes, s->swf))
        {
            s->image = fvm_debug_movie_image(c, c->swf_bytes);
        }
        else
        {
            s->image = fvm_debug_movie_image(c, s->swf);
            if (!s->image)
            {
                s->image = next_debug_image();
            }
        }
        const FVM_Result installed = fvm_debug_install_sources(c, s);
        fvm_debug_release_sources(s);
        return installed;
    }
    catch (FVM_Result result)
    {
        delete s;
        return result;
    }
    catch (...)
    {
        delete s;
        return FVM_OUT_OF_MEMORY;
    }
}


/* Discard symbols only outside live execution/debugger views. */
extern "C" FVM_Result fvm_debug_clear_symbols(FVM_Context *c)
{
    if (!c || c->destroying || c->avm1_execution_depth || c->crash.active || c->crash.busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_debug_symbols_destroy(c->crash.symbols);
    c->crash.symbols = 0;
    return FVM_OK;
}


#include "source_debug_query.inc"
