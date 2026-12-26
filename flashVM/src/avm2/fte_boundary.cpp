/* Copyright (c) 2026 bhgv
 * [GC:] EN: Navigate actual shaped atom intervals and full-leaf Unicode breaks.
 * RU: Навигация по реальным интервалам атомов и границам Unicode целого листа.
 */
#include "fte_boundary.hpp"
#include "fte_layout_source.h"
#include "../core/value_vector_root_scope.hpp"
#include "fte_line_display.hpp"
#include "fte_line_style.hpp"
#include "fte_config.hpp"
#include "fte_unicode_boundaries.hpp"
#include "content_storage.hpp"
#include "core_members.hpp"
#include "../core/execution_work_scope.hpp"
#include <new>
#ifdef FVM_HAS_FONTS
#include "wordbreak.h"
#endif

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;


/* EN: Keep the closest strict candidate; -1 denotes no candidate yet.
 * RU: Сохранять ближайшего строгого кандидата; -1 означает его отсутствие. */
void consider(long candidate, long index, bool forward, long &nearest)
{
    if (forward ? candidate > index && (nearest < 0 || candidate < nearest) :
        candidate < index && (nearest < 0 || candidate > nearest))
    {
        nearest = candidate;
    }
}


/* [GC:] EN: Scan the validated chain's contiguous valid prefix. For atom
 * navigation, use stored cluster edges plus line edges for consumed separators.
 * RU: Обойти непрерывный действительный префикс проверенной цепочки. Для атомов
 * использовать сохранённые края кластеров и края строк для разделителей. */
FVM_Result prefix(FVM_Context *context, FVM_Object *block, long length, long index,
    bool forward, bool atoms, FVM_ExecutionWorkScope &work, long &covered, long &nearest)
{
    for (FVM_Object *line = load_slot(block, LibraryFirst + BlockFirstLine).object; line;
        line = line_load(line, LineNext).object)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (!core_name(line_load(line, LineValidity), "valid") ||
            line_load(line, LineBegin).number != covered)
        {
            break;
        }
        const double count = line_load(line, LineLength).number;
        if (!(count > 0 && count <= length - covered))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const long end = covered + static_cast<long>(count);
        if (atoms)
        {
            size_t size = 0;
            status = fvm_fte_line_atom_count(context, line, &size);
            if (status != FVM_OK)
            {
                return status;
            }
            consider(covered, index, forward, nearest);
            consider(end, index, forward, nearest);
            for (size_t i = 0; i < size; ++i)
            {
                status = work.step();
                FVM_FTEAtom atom;
                if (status == FVM_OK)
                {
                    status = fvm_fte_line_atom(context, line, i, &atom);
                }
                if (status != FVM_OK)
                {
                    return status;
                }
                if (atom.begin < static_cast<size_t>(covered) || atom.end > static_cast<size_t>(end) ||
                    atom.begin >= atom.end)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                consider(static_cast<long>(atom.begin), index, forward, nearest);
                consider(static_cast<long>(atom.end), index, forward, nearest);
            }
        }
        covered = end;
    }
    return FVM_OK;
}


/* [GC:] EN: Use exactly the layout's locale and Unicode classifier on the
 * whole leaf; never treat a wrapped line's start as a word boundary by itself.
 * RU: Применить локаль раскладки и классификатор Unicode целого листа;
 * начало перенесённой строки само по себе не является границей слова. */
FVM_Result word_boundary(FVM_Context *context, FVM_Object *element, const FVM_Value &raw,
    long index, bool forward, FVM_ExecutionWorkScope &work, long &nearest)
{
#ifdef FVM_HAS_FONTS
    FTELineStyle style;
    FVM_Result status = fte_line_style(context, *element, style);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<size_t> units;
    fvm_detail::vector<char> words;
    fvm_detail::vector<char> graphemes;
    status = fvm_fte_classify_boundaries(raw, style.language, work, units, words, graphemes);
    if (status != FVM_OK)
    {
        return status;
    }
    consider(0, index, forward, nearest);
    const size_t bytes = units.size() - 1;
    for (size_t i = 1; i <= bytes; ++i)
    {
        if (units[i] != FVM_FTE_NO_BOUNDARY)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            if (i == bytes || words[i - 1] == WORDBREAK_BREAK)
            {
                consider(static_cast<long>(units[i]), index, forward, nearest);
            }
        }
    }
    return FVM_OK;
#else
    (void)context;
    (void)element;
    (void)raw;
    (void)index;
    (void)forward;
    (void)work;
    (void)nearest;
    return FVM_UNSUPPORTED;
#endif
}
}

namespace fvm_avm2
{


/* EN/RU: Contract in fte_boundary.hpp. / Контракт в fte_boundary.hpp. */
bool fte_boundary_method(const FVM_Value &name, FVM_FTEBoundaryKind &kind)
{
    if (core_name(name, "findNextAtomBoundary"))
    {
        kind = FVM_FTE_NEXT_ATOM;
    }
    else if (core_name(name, "findPreviousAtomBoundary"))
    {
        kind = FVM_FTE_PREVIOUS_ATOM;
    }
    else if (core_name(name, "findNextWordBoundary"))
    {
        kind = FVM_FTE_NEXT_WORD;
    }
    else if (core_name(name, "findPreviousWordBoundary"))
    {
        kind = FVM_FTE_PREVIOUS_WORD;
    }
    else
    {
        return false;
    }
    return true;
}
}


/* [GC:] EN/RU: Contract in fte_boundary.h. / Контракт в fte_boundary.h. */
extern "C" FVM_Result fvm_fte_block_boundary(FVM_Context *context, FVM_Object *block,
    long index, FVM_FTEBoundaryKind kind, long *out)
try
{
    if (!context || !block || block->owner != context || !out || index < 0 ||
        kind < FVM_FTE_NEXT_ATOM || kind > FVM_FTE_PREVIOUS_WORD ||
        library_value_id(context, object(block)) != NativeTextBlock ||
        block->indexed.find(LibraryFirst + BlockCreationResult) == block->indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value content = load_slot(block, LibraryFirst + BlockContent);
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = object(0);
    FVM_Object *leaf = 0;
    if (content.type != FVM_VALUE_NULL)
    {
        const FVM_Result prepared = fvm_fte_layout_source(context, content.object, &values[0], &leaf);
        if (prepared != FVM_OK)
        {
            return prepared;
        }
    }
    const FVM_Value &raw = values[0];
    size_t units = 0;
    FVM_ExecutionWorkScope work(context);
    if (raw.type != FVM_VALUE_NULL)
    {
        const size_t bytes = fvm_value_string_size(&raw);
        if (bytes > FVM_FTE_BOUNDARY_MAX_BYTES)
        {
            return FVM_UNSUPPORTED;
        }
        for (size_t i = 0; i < bytes; ++i)
        {
            const FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
        }
        const FVM_Result status = fvm_value_get_utf16(&raw, 0, 0, &units);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (static_cast<size_t>(index) > units)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!units)
    {
        return FVM_NOT_FOUND;
    }
    // EN: Validate chain and the indexed character, using the last character at EOF.
    // RU: Проверить цепочку и индексированный символ, в конце — последний символ.
    const long length = static_cast<long>(units);
    const long probe = index == length ? length - 1 : index;
    FVM_Value line;
    FVM_Result status = fvm_fte_line_at_char(context, block, probe, &line);
    if (status != FVM_OK)
    {
        return status;
    }
    if (line.type == FVM_VALUE_NULL)
    {
        return FVM_NOT_FOUND;
    }
    const bool atoms = kind == FVM_FTE_NEXT_ATOM || kind == FVM_FTE_PREVIOUS_ATOM;
    const bool forward = kind == FVM_FTE_NEXT_ATOM || kind == FVM_FTE_NEXT_WORD;
    long covered = 0;
    long nearest = -1;
    status = prefix(context, block, length, index, forward, atoms, work, covered, nearest);
    if (status != FVM_OK)
    {
        return status;
    }
    if (probe >= covered)
    {
        return FVM_NOT_FOUND;
    }
    if (!atoms)
    {
        if (!leaf)
        {
            return FVM_INVALID_ARGUMENT;
        }
        status = word_boundary(context, leaf, raw, index, forward, work, nearest);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (nearest > covered || (forward && nearest < 0 && covered < length))
    {
        return FVM_NOT_FOUND;
    }
    *out = nearest;
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
catch (...)
{
    return FVM_ERROR;
}
