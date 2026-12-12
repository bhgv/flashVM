/* Copyright (c) 2026 bhgv
 * EN: Parse matched SWD data and share native source maps across debugger owners.
 * RU: Разбирать согласованные SWD и разделять нативные карты исходников между потоками.
 */
#include "flashvm/source_debug.h"
#include "../swf/decode.hpp"
#include "../avm1/action_codes.h"
#include "../avm1/function_record.hpp"
#include "../swf/record_constants.h"
#include "crash_internal.hpp"
#include "source_debug_constants.h"
#include "debug_snapshot.h"
#include "source_origin.hpp"
#include "debug_condition.hpp"
#include <map>
#include <utility>
#include "source_debug_view.h"
#include "../../ports/channel_sync.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>

#include "source_debug_records.inc"

using namespace fvm_swd_records;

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
    size_t bytes;                                      /* Canonical movie and input SWD storage budget. */
    size_t owners;                                     /* Protected by the port registry lock. */

    FVM_DebugSourceData() : points_lock(fvm_port_sync_create()), image(0), bytes(0), owners(1) {}
    ~FVM_DebugSourceData()
    {
        if (points_lock)
        {
            fvm_port_sync_destroy(points_lock);
        }
    }
};


#include "source_debug_registry.inc"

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


#include "source_debug_crash_lines.inc"


/* A cold bounded content lookup supports owned/copy-transported AVM1 bodies without name
 * collisions. */
FVM_Result find(const FVM_DebugSourceData &s,
                const void *raw,
                size_t size,
                unsigned long offset,
                const Line *&line,
                size_t &body_start,
                size_t &work,
                size_t &matches,
                bool unique,
                bool &ambiguous)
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
    size_t at = 0;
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
                    ambiguous = true;
                    return FVM_NOT_FOUND;
                }
                if (line && (line->module != candidate->module || line->line != candidate->line))
                {
                    ambiguous = true;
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


/* EN: Resolve copied code across all bundles under one lookup budget.
 * RU: Сопоставить копию кода со всеми картами в пределах общего лимита. */
FVM_Result copied_location(const FVM_DebugSourceSet &set, const void *body, size_t size, unsigned long offset,
    bool unique, const FVM_DebugSourceData *&data, const Line *&line, size_t &origin)
{
    size_t work = 0, matches = 0;
    data = 0;
    for (size_t i = 0; i < set.images.size(); ++i)
    {
        const Line *found = 0;
        size_t at = 0;
        bool ambiguous = false;
        const FVM_Result result = find(*set.images[i], body, size, offset, found, at, work, matches, unique, ambiguous);
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (ambiguous || (result == FVM_OK && data))
        {
            return FVM_NOT_FOUND;
        }
        if (result == FVM_OK)
        {
            data = set.images[i];
            line = found;
            origin = at;
        }
    }
    return data ? FVM_OK : FVM_NOT_FOUND;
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
const FVM_DebugSourceData *live_image(const FVM_DebugSymbols &symbols, const FVM_CrashActivation &frame)
{
    if (frame.source_origin != FVM_SWD_ORIGIN_PENDING)
    {
        return frame.source_image;
    }
    frame.source_origin = FVM_SWD_ORIGIN_MISSING;
    const FVM_DebugOrigin *known = frame_origin(frame);
    if (known)
    {
        const FVM_DebugSourceData *data = bound_image(symbols, known->image);
        if (data && known->offset <= data->swf.size() &&
            known->size <= data->swf.size() - known->offset && known->size <= frame.source_size &&
            (known->size == frame.source_size ||
             (frame.source_size - known->size == 1 && frame.source[known->size] == FVM_AVM1_ACTION_END)) &&
            !std::memcmp(data->swf.begin() + known->offset, frame.source, known->size))
        {
            frame.source_origin = known->offset;
            frame.source_image = data;
        }
    }
    else if (frame.source_size)
    {
        const Line *last;
        size_t start;
        const unsigned long end = static_cast<unsigned long>(frame.source_size - 1);
        const FVM_DebugSourceData *data = 0;
        if (copied_location(symbols.set, frame.source, frame.source_size, end, true, data, last, start) == FVM_OK)
        {
            frame.source_origin = start;
            frame.source_image = data;
        }
    }
    return frame.source_image;
}


/* EN: Resolve only locations within the activation's bytecode body.
 * RU: Сопоставлять только координаты в пределах байткода этого кадра. */
const Line *live_line(const FVM_DebugSymbols &symbols, const FVM_CrashActivation *frame, unsigned long offset,
                      bool own_body = false)
{
    if (!frame || frame->external || offset >= frame->source_size)
    {
        return 0;
    }
    const FVM_DebugSourceData *data = live_image(symbols, *frame);
    if (!data)
    {
        return 0;
    }
    const FVM_DebugOrigin *known = frame_origin(*frame);
    if (known && offset >= known->size)
    {
        return 0;
    }
    return own_body ? crash_line(*data, *frame, offset) : nearest(*data, frame->source_origin, offset);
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
        const FVM_DebugSourceData *data = live_image(*context->crash.symbols, *frame);
        const size_t origin = frame->source_origin;
        if (data && origin <= data->swf.size() &&
            offset <= data->swf.size() - origin && size <= data->swf.size() - origin - offset)
        {
            result.image = data->image;
            result.offset = origin + offset;
            result.size = size;
        }
    }
    return result;
}


#include "source_debug_points.inc"


/* Attach fully parsed, matching source metadata atomically; failed imports retain old symbols. */
static FVM_Result load_swd(FVM_Context *c, const void *swf, size_t swf_size, const void *swd, size_t swd_size,
    bool replace)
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
        FVM_DebugSourceData *previous = same_image(c->crash.symbols, s->swf);
        parse(*s, swd, swd_size, debug_id(s->swf));
        if (previous && !replace)
        {
            delete s;
            return FVM_OK;
        }
        s->bytes = s->swf.size() + swd_size;
        if (previous)
        {
            s->image = previous->image;
        }
        else if (fvm_debug_same_movie(c->swf_bytes, s->swf))
        {
            s->image = fvm_debug_loaded_image(c);
        }
        else
        {
            s->image = fvm_debug_next_image();
        }
        const FVM_Result installed = s->image ? attach_image(c, s, previous) : FVM_UNSUPPORTED;
        release_image(s);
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


/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result
fvm_debug_load_swd(FVM_Context *c, const void *swf, size_t swf_size, const void *swd, size_t swd_size)
{
    return load_swd(c, swf, swf_size, swd, swd_size, true);
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" FVM_Result fvm_debug_add_swd(FVM_Context *c, const void *swf, size_t swf_size, const void *swd, size_t swd_size)
{
    return load_swd(c, swf, swf_size, swd, swd_size, false);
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
    fvm_debug_source_step_clear(c);
    return FVM_OK;
}


#include "source_debug_query.inc"
