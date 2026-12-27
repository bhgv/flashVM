/* Copyright (c) 2026 bhgv
 * [GC:] EN: Compose one detached FTE line from the existing shaped text engine.
 * All font/layout/path ownership is local until the completed snapshot transfers.
 * RU: Скомпоновать независимую строку FTE существующим движком шейпинга.
 * Владение шрифтом, раскладкой и контуром локально до передачи снимка.
 */
#include "fte_line_layout.h"
#include "fte_atoms_snapshot.hpp"
#include "fte_layout_source.h"
#include "fte_layout_runs.hpp"
#include "fte_line_paints.hpp"
#include "fte_tab_origin.hpp"
#include "fte_tab_validation.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "fte_line_style.hpp"
#include "font_lookup.h"
#include "content_storage.hpp"
#include "initializer.hpp"
#include "../capi/text_layout_internal.hpp"
#include "../capi/text_layout_constants.h"
#include "../core/execution_work_scope.hpp"
#include "../core/string_internal.hpp"
#include <new>
#include <memory>
#include <cstring>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;
const size_t MaxTextBytes = 16384;   /* Native layout input limit / Лимит входа раскладки. */
const size_t MaxScalars = 4096;      /* Native scalar limit / Лимит скаляров раскладки. */
const double DefaultTabPeriod = 36; /* Default tab grid (px) / Шаг табуляции (px). */

/* EN: Own independent font/layout/path handles until return or transfer.
 * RU: Владеть независимыми шрифтом, раскладкой и контуром до возврата/передачи. */
struct Resources
{
    FVM_Font *font;          /* Exact opened face / Открытый точный шрифт. */
    FVM_TextLayout *layout;  /* Temporary layout / Временная раскладка. */
    FVM_Path *path;          /* Detached painted geometry / Независимая геометрия. */


    /* EN: Initialize all three handles empty. RU: Обнулить все три дескриптора. */
    Resources() : font(0), layout(0), path(0)
    {
    }


    /* EN: Destroy all still-owned handles on every exit.
     * RU: Освободить все ещё принадлежащие записи дескрипторы при любом выходе. */
    ~Resources()
    {
        fvm_path_destroy(path);
        fvm_text_layout_destroy(layout);
        fvm_font_destroy(font);
    }

private:
    Resources(const Resources &);            /* Unique owner / Единственный владелец. */
    Resources &operator=(const Resources &); /* No copying / Без копирования. */
};

/* EN: Map UTF-16 start to a byte boundary; reject split surrogates/CRLF and
 * malformed or lone-surrogate input, and account for the complete leaf scan.
 * RU: Найти байтовую границу start в UTF-16; отклонить разрыв суррогатной пары
 * или CRLF, ошибочный/одиночный суррогат; учесть полный проход по листу. */
FVM_Result source_offset(const FVM_Value &text, size_t start, FVM_ExecutionWorkScope &work, size_t &byte)
{
    if (text.type != FVM_VALUE_STRING || !text.string)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = fvm_value_string_size(&text);
    if (size > MaxTextBytes)
    {
        return FVM_UNSUPPORTED;
    }
    size_t units = 0;
    size_t at = 0;
    size_t scalars = 0;
    byte = size;
    while (at < size)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (++scalars > MaxScalars)
        {
            return FVM_UNSUPPORTED;
        }
        if (units == start)
        {
            byte = at;
        }
        unsigned long cp = 0;
        status = fvm_string_read(text.string, size, at, cp);
        if (status != FVM_OK)
        {
            return status;
        }
        if (cp >= 0xD800UL && cp <= 0xDFFFUL)
        {
            return FVM_UNSUPPORTED;
        }
        units += cp >= 0x10000UL ? 2 : 1;
    }
    if (start > units || (start != units && byte == size) ||
        (byte && byte < size && text.string[byte - 1] == '\r' && text.string[byte] == '\n'))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}

/* EN: Detect bidi anywhere in the shaped suffix, budgeted as before.
 * RU: Определить bidi во всём сформированном остатке, с прежним учётом работы. */
FVM_Result detect_bidi(const FVM_TextLayout *layout, FVM_ExecutionWorkScope &work, bool &bidi)
{
    FVM_TextLayoutMetrics metrics;
    FVM_Result status = fvm_text_layout_metrics(layout, &metrics);
    for (size_t i = 0; status == FVM_OK && i < metrics.glyph_count; ++i)
    {
        status = work.step();
        FVM_TextLayoutGlyph glyph;
        if (status == FVM_OK)
        {
            status = fvm_text_layout_glyph(layout, i, &glyph);
        }
        if (status == FVM_OK && glyph.bidi_level != 0)
        {
            bidi = true;
        }
    }
    return status;
}

/* EN: Copy line-zero metrics and its glyph contours into an owned baseline-local
 * path. Source is a borrowed UTF-8 suffix; length counts consumed UTF-16 units.
 * RU: Скопировать метрики нулевой строки и её контуры в независимый контур
 * относительно базовой линии. Source — заимствованный остаток UTF-8;
 * length — число потреблённых единиц UTF-16. */
FVM_Result snapshot(Resources &resources, const FVM_Value &text, size_t offset,
    const char *language, double width, int fit, FVM_ExecutionWorkScope &work,
    FVM_FTELineLayout &line, FVM_FTEAtomTable *atoms,
    const fvm_detail::vector<FVM_FTELayoutRun> &runs, const fvm_detail::vector<size_t> &ends,
    bool bidi, bool contextual)
{
    const char *source = text.string + offset;
    const size_t size = fvm_value_string_size(&text) - offset;
    FVM_TextLayoutLine first;
    FVM_Result status = fvm_text_layout_line(resources.layout, 0, &first);
    if (status != FVM_OK)
    {
        return status;
    }
    if ((!bidi && first.direction != FVM_TEXT_LTR) || first.byte_start != (contextual ? offset : 0) ||
        first.byte_next <= first.byte_start || first.byte_next - first.byte_start > size)
    {
        return FVM_UNSUPPORTED;
    }
    if (!fit && first.advance > width)
    {
        line.outcome = FVM_FTE_LINE_INSUFFICIENT_WIDTH;
        return FVM_OK;
    }
    // EN: Mixed font spans still use the old suffix layout; do not guess their bidi context.
    // RU: Смешанные шрифты пока раскладываются по остатку; не угадывать их bidi-контекст.
    if (bidi && !contextual && (offset || first.byte_end != size || first.byte_next != size || std::memchr(source, '\t', size)))
    {
        return FVM_UNSUPPORTED;
    }
    const size_t consumed_bytes = first.byte_next - first.byte_start;
    FVM_Value consumed;
    status = fvm_value_string_bytes(&consumed, source, consumed_bytes);
    if (status == FVM_OK)
    {
        status = fvm_string_unit_count(consumed, line.length);
    }
    FVM_TextLayoutLineBox box;
    if (status == FVM_OK)
    {
        status = fvm_text_layout_line_box(resources.layout, 0, box);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (atoms)
    {
        status = fvm_fte_snapshot_atoms(resources.layout, first, text, offset, language,
            box.ascent, box.descent, work, *atoms, bidi);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    status = fvm_path_create(&resources.path);
    if (status == FVM_OK)
    {
        status = fvm_fte_snapshot_ink(resources.layout, first, runs, ends, offset, work, resources.path, line);
    }
    if (status == FVM_OK)
    {
        line.outcome = FVM_FTE_LINE_SUCCESS;
        line.ascent = box.ascent;
        line.descent = box.descent;
        line.leading = box.leading;
        line.advance = first.advance;
        line.unjustified_advance = box.unjustified_advance;
        line.has_tabs = std::memchr(source, '\t', consumed_bytes) ? 1 : 0;
        line.path = resources.path;
        resources.path = 0;
    }
    return status;
}

/* EN: Admit source for SpaceJustifier with its current no-tabs policy.
 * Hard separators are allowed; charge each decoded source scalar.
 * RU: Допустить источник SpaceJustifier с нынешним запретом табуляции.
 * Разделители разрешены; учесть каждый декодированный символ. */
FVM_Result justify_source(const FVM_Value &text, FVM_ExecutionWorkScope &work)
{
    const size_t size = fvm_value_string_size(&text);
    size_t at = 0;
    while (at < size)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        unsigned long cp = 0;
        status = fvm_string_read(text.string, size, at, cp);
        if (status != FVM_OK)
        {
            return status;
        }
        if (cp == FVM_TEXT_LAYOUT_TAB)
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Prepare an immutable result from rooted text/style; no state commit.
 * RU: Подготовить независимый результат удерживаемых текста/стиля, без публикации состояния. */
FVM_Result compose(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object &element, size_t start, double width, int fit, const double *stops, size_t count,
    int mode, const FVM_TextTabAlignment *alignments, FVM_FTELineLayout &line,
    FVM_FTEAtomTable *atoms, int base_level)
{
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Object *leaf = 0;
    fvm_detail::vector<FVM_FTELayoutRun> runs;
    fvm_detail::vector<size_t> ends;
    FVM_Result status = library_value_id(context, object(&element)) == NativeGroupElement ?
        fvm_fte_group_layout_runs(context, &element, values[0], leaf, runs) :
        fvm_fte_layout_source(context, &element, &values[0], &leaf);
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_Value &text = values[0];
    size_t byte = 0;
    status = source_offset(text, start, work, byte);
    if (status != FVM_OK)
    {
        return status;
    }
    if (mode != FVM_FTE_JUSTIFY_NONE)
    {
        status = justify_source(text, work);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    line.begin = start;
    line.specified_width = width;
    const size_t size = fvm_value_string_size(&text) - byte;
    if (!size)
    {
        line.outcome = FVM_FTE_LINE_COMPLETE;
        return FVM_OK;
    }
    FTELineStyle style;
    if (!leaf)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (runs.empty())
    {
        status = fte_line_style(context, *leaf, style);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    else
    {
        style = runs[0].style;
    }
    Resources resources;
    FVM_TextLayoutOptions options;
    options.max_width = width > 0 ? width : FVM_TEXT_LAYOUT_MIN_WIDTH;
    options.line_height = 0;
    options.direction = base_level ? FVM_TEXT_RTL : FVM_TEXT_LTR;
    options.alignment = mode == FVM_FTE_JUSTIFY_NONFINAL ? FVM_TEXT_ALIGN_JUSTIFY :
        mode == FVM_FTE_JUSTIFY_ALL ? FVM_TEXT_ALIGN_JUSTIFY_ALL : FVM_TEXT_ALIGN_LEFT;
    options.language = style.language;
    const bool contextual = runs.size() <= 1;
    if (!contextual)
    {
        status = fvm_fte_layout_mixed_faces(context, movie, text, byte, runs, options,
            stops, count, DefaultTabPeriod, alignments, mode == FVM_FTE_JUSTIFY_NONFINAL,
            work, &resources.layout, ends);
    }
    else
    {
        status = fvm_avm2_open_fte_font(context, movie, &style.face.family, style.face.variant,
            style.face.embedded, style.face.pixels, &resources.font);
        if (status == FVM_OK)
        {
            status = fvm_text_layout_create_grid_line(resources.font, text.string, size + byte, byte, &options,
                style.flags, stops, count, DefaultTabPeriod, &resources.layout, alignments,
                mode == FVM_FTE_JUSTIFY_NONFINAL);
        }
    }
    bool bidi = base_level != 0;
    if (status == FVM_OK)
    {
        status = detect_bidi(resources.layout, work, bidi);
    }
    if (status == FVM_OK && bidi && mode != FVM_FTE_JUSTIFY_NONE)
    {
        return FVM_UNSUPPORTED;
    }
    if (status == FVM_OK)
    {
        line.color = style.color;
        line.alpha = style.alpha;
        status = snapshot(resources, text, byte, style.language, width, fit, work, line, atoms, runs, ends,
            bidi, contextual);
    }
    return status;
}


/* [GC:] EN: Shared transaction; optionally prepare an atom table with the outline.
 * RU: Общая транзакция; при запросе подготовить таблицу атомов вместе с контуром. */
FVM_Result compose_entry(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, const double *stops, size_t count,
    double offset, int mode, const FVM_TextTabAlignment *alignments,
    FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms, int base_level = 0)
{
    using namespace fvm_avm2;
    using namespace fvm_movieclip_storage;
    if (!context || !movie || movie->owner != context ||
        (movie->library && movie->library->owner != context) || !element || !out ||
        (library_value_id(context, object(element)) != NativeTextElement &&
            library_value_id(context, object(element)) != NativeGroupElement) ||
        !(width >= 0 && width <= FVM_TEXT_LAYOUT_MAX_EXTENT) ||
        !(offset >= -FVM_TEXT_LAYOUT_MAX_EXTENT && offset <= FVM_TEXT_LAYOUT_MAX_EXTENT) ||
        (fit != 0 && fit != 1) || mode < FVM_FTE_JUSTIFY_NONE || mode > FVM_FTE_JUSTIFY_ALL ||
        (base_level != 0 && base_level != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count > FVM_TEXT_LAYOUT_MAX_TAB_STOPS || (!stops && count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!(stops[i] >= 0 && stops[i] <= FVM_TEXT_LAYOUT_MAX_EXTENT) || (i && stops[i] <= stops[i - 1]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (alignments && !valid_fte_tab_alignments(alignments, count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    double local[FVM_TEXT_LAYOUT_MAX_TAB_STOPS];
    FVM_TextTabAlignment local_alignments[FVM_TEXT_LAYOUT_MAX_TAB_STOPS];
    if (offset != 0)
    {
        size_t local_count = 0;
        const FVM_Result grid = fte_local_tab_grid(stops, count, offset, DefaultTabPeriod, local, local_count,
            alignments, alignments ? local_alignments : 0);
        if (grid != FVM_OK)
        {
            return grid;
        }
        stops = local;
        count = local_count;
        if (alignments)
        {
            alignments = local_alignments;
        }
    }
    try
    {
        FVM_FTELineLayout prepared = FVM_FTELineLayout();
        std::auto_ptr<FVM_FTEAtomTable> table(atoms ? new FVM_FTEAtomTable : 0);
        const FVM_Result status = compose(context, movie, *element, start, width, fit, stops, count,
            mode, alignments, prepared, table.get(), base_level);
        if (status == FVM_OK)
        {
            *out = prepared;
            if (atoms)
            {
                *atoms = prepared.outcome == FVM_FTE_LINE_SUCCESS ? table.release() : 0;
            }
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
}

/* EN/RU: Contract in fte_line_layout.h. / Контракт в fte_line_layout.h. */
extern "C" FVM_Result fvm_fte_compose_line(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, FVM_FTELineLayout *out)
{
    return compose_entry(context, movie, element, start, width, fit, 0, 0, 0, FVM_FTE_JUSTIFY_NONE, 0, out, 0);
}

/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_compose_line_atoms(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms)
{
    return atoms ? compose_entry(context, movie, element, start, width, fit, 0, 0, 0, FVM_FTE_JUSTIFY_NONE, 0, out, atoms) : FVM_INVALID_ARGUMENT;
}

/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_compose_line_start_tabs(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, const double *stops, size_t count,
    FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms)
{
    return atoms ? compose_entry(context, movie, element, start, width, fit, stops, count, 0, FVM_FTE_JUSTIFY_NONE, 0, out, atoms)
        : FVM_INVALID_ARGUMENT;
}

/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_compose_line_tab_offset(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, const double *stops, size_t count,
    double offset, FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms)
{
    return atoms ? compose_entry(context, movie, element, start, width, fit, stops, count, offset, FVM_FTE_JUSTIFY_NONE, 0, out, atoms)
        : FVM_INVALID_ARGUMENT;
}

/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_compose_line_aligned_tabs(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, const double *stops,
    const FVM_TextTabAlignment *alignments, size_t count, double offset, FVM_FTELineLayout *out,
    FVM_FTEAtomTable **atoms)
{
    return atoms ? compose_entry(context, movie, element, start, width, fit, stops, count,
        offset, FVM_FTE_JUSTIFY_NONE, alignments, out, atoms) : FVM_INVALID_ARGUMENT;
}

/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_compose_line_justified(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, int mode, FVM_FTELineLayout *out,
    FVM_FTEAtomTable **atoms)
{
    return atoms ? compose_entry(context, movie, element, start, width, fit, 0, 0, 0, mode, 0, out, atoms)
        : FVM_INVALID_ARGUMENT;
}

/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_compose_line_bidi(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, int base_level,
    FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms)
{
    return atoms ? compose_entry(context, movie, element, start, width, fit, 0, 0, 0,
        FVM_FTE_JUSTIFY_NONE, 0, out, atoms, base_level) : FVM_INVALID_ARGUMENT;
}
