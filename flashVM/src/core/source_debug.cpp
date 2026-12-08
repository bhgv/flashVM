/* Copyright (c) 2026 bhgv
 * EN: Parse matched SWD data and share native source maps across debugger owners.
 * RU: Разбирать согласованные SWD и разделять нативные карты исходников между потоками.
 */
#include "flashvm/source_debug.h"
#include "../swf/decode.hpp"
#include "../swf/record_constants.h"
#include "crash_internal.hpp"
#include "source_debug_constants.h"
#include "debug_condition.hpp"
#include <map>
#include <utility>
#include "source_debug_view.h"
#include "../../ports/channel_sync.h"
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
    size_t owners;                                     /* Protected by the port registry lock. */

    FVM_DebugSourceData() : points_lock(fvm_port_sync_create()), owners(1) {}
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


/* Resolve a live immutable body once per activation. The last byte identifies
 * every possible origin with at least one source record within that body. */
const Line *live_line(const FVM_DebugSourceData &s, FVM_CrashActivation *frame, unsigned long offset)
{
    if (!frame || frame->external || offset >= frame->source_size)
    {
        return 0;
    }
    if (frame->source_origin == FVM_SWD_ORIGIN_PENDING)
    {
        frame->source_origin = FVM_SWD_ORIGIN_MISSING;
        if (frame->source_size <= s.swf.size())
        {
            const Line *last;
            size_t start;
            unsigned long end = static_cast<unsigned long>(frame->source_size - 1);
            if (find(s, frame->source, frame->source_size, end, last, start, true) == FVM_OK)
            {
                frame->source_origin = start;
            }
        }
    }
    if (frame->source_origin == FVM_SWD_ORIGIN_MISSING)
    {
        return 0;
    }
    return nearest(s, frame->source_origin, offset);
}
} // namespace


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


/* Expose embedded module count without loading external source paths. */
extern "C" FVM_Result fvm_debug_source_count(FVM_Context *c, size_t *count)
{
    if (!c || !count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *count = c->crash.symbols ? c->crash.symbols->data.modules.size() : 0;
    return FVM_OK;
}


/* Return one immutable SWD source file. */
extern "C" FVM_Result fvm_debug_source_at(FVM_Context *c,
                                          size_t index,
                                          unsigned long *id,
                                          const char **name,
                                          size_t *name_size,
                                          const char **text,
                                          size_t *text_size)
{
    if (!c || !id || !name || !name_size || !text || !text_size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->crash.symbols || index >= c->crash.symbols->data.modules.size())
    {
        return FVM_NOT_FOUND;
    }
    const Module &m = c->crash.symbols->data.modules[index];
    *id = m.id;
    *name = m.name.data();
    *name_size = m.name.size();
    *text = m.text.data();
    *text_size = m.text.size();
    return FVM_OK;
}


/* Resolve a copied body only when its DebugID-associated mapping is unambiguous. */
extern "C" FVM_Result fvm_debug_source_position(
    FVM_Context *c, const void *body, size_t size, unsigned long offset, FVM_DebugSourcePosition *out)
{
    if (!c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->crash.symbols)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData &s = c->crash.symbols->data;
    const Line *line;
    size_t start = 0;
    FVM_Result result = find(s, body, size, offset, line, start);
    if (result != FVM_OK)
    {
        return result;
    }
    const Module *m = module(s, line->module);
    FVM_DebugSourcePosition p;
    p.module_id = m->id;
    p.source = m->name.data();
    p.source_size = m->name.size();
    p.line = line->line;
    if (!line_text(*m, line->line, p.line_text, p.line_size))
    {
        return FVM_NOT_FOUND;
    }
    *out = p;
    return FVM_OK;
}


/* Current source lookup is a cold debugger operation, not an instruction-time scan. */
extern "C" FVM_Result fvm_debug_current_source(FVM_Context *c, FVM_DebugSourcePosition *out)
{
    if (!c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->crash.symbols || !c->crash.active || c->crash.active->external)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData &data = c->crash.symbols->data;
    const Line *line = live_line(data, c->crash.active, c->debug_offset);
    if (!line)
    {
        return FVM_NOT_FOUND;
    }
    const Module *source = module(data, line->module);
    FVM_DebugSourcePosition position;
    position.module_id = source->id;
    position.source = source->name.data();
    position.source_size = source->name.size();
    position.line = line->line;
    if (!line_text(*source, line->line, position.line_text, position.line_size))
    {
        return FVM_NOT_FOUND;
    }
    *out = position;
    return FVM_OK;
}


/* Recover a declared register name only within the matched body's source region. */
extern "C" FVM_Result fvm_debug_register_name(FVM_Context *c,
                                              const void *body,
                                              size_t size,
                                              unsigned long offset,
                                              unsigned int reg,
                                              const char **name,
                                              size_t *name_size)
{
    if (!c || !name || !name_size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->crash.symbols)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_DebugSourceData &s = c->crash.symbols->data;
    const Line *line;
    size_t start = 0;
    FVM_Result result = find(s, body, size, offset, line, start, true);
    if (result != FVM_OK)
    {
        return result;
    }
    const Register *best = 0;
    bool ambiguous = false;
    for (size_t i = 0; i < s.registers.size(); ++i)
    {
        const Register &r = s.registers[i];
        if (r.slot != reg || r.offset < start || r.offset > start + offset)
        {
            continue;
        }
        if (!best || r.offset > best->offset)
        {
            best = &r;
            ambiguous = false;
        }
        else if (r.offset == best->offset && r.name != best->name)
        {
            ambiguous = true;
        }
    }
    if (!best || ambiguous)
    {
        return FVM_NOT_FOUND;
    }
    *name = best->name.data();
    *name_size = best->name.size();
    return FVM_OK;
}
