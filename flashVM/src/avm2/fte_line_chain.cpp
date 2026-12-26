/* Copyright (c) 2026 bhgv
 * [GC:] EN: TextBlock owns a doubly linked list of real line display objects.
 * RU: TextBlock владеет двусвязным списком настоящих объектов строк сцены.
 */
#include "fte_line_display.hpp"
#include "fte_layout_source.h"
#include "../core/value_vector_root_scope.hpp"
#include "fte_config.hpp"
#include "content_storage.hpp"
#include "initializer.hpp"
#include "core_members.hpp"
#include "vector_value.hpp"
#include "flashvm/text_layout.h"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include <new>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;
const size_t MaxLines = 4096; /* At most one line per admitted scalar / Не более строки на скаляр. */

/* EN: Borrow or update initialized block slots. RU: Заимствовать или обновить готовые поля блока. */
FVM_Value field(FVM_Object *block, BlockSlot slot)
{
    return load_slot(block, LibraryFirst + slot);
}


/* [GC:] EN: Publish value into the initialized slot of a rooted block.
 * RU: Опубликовать value в готовом поле slot удерживаемого block. */
void store(FVM_Object *block, BlockSlot slot, const FVM_Value &value)
{
    block->indexed[LibraryFirst + slot] = value;
}


/* EN: Borrow a static status string; the caller publishes the returned primitive.
 * RU: Заимствовать постоянную строку статуса; вызывающий публикует результат. */
FVM_Value label(const char *text)
{
    FVM_Value value;
    fvm_value_string(&value, text);
    return value;
}

/* [GC:] EN: Ensure only a fully constructed local block enters chain operations.
 * RU: Допускать только полностью сконструированный локальный блок. */
bool valid_block(FVM_Context *context, FVM_Object *block)
{
    return context && block && block->owner == context &&
        library_value_id(context, object(block)) == NativeTextBlock &&
        block->indexed.find(LibraryFirst + BlockCreationResult) != block->indexed.end();
}

/* [GC:] EN: Validate all links before any mutation; charge bounded traversal work.
 * RU: Проверить все ссылки до изменений; учесть ограниченную работу обхода. */
FVM_Result validate_chain(FVM_Object *block, FVM_Object *first, FVM_Object *last, bool prefix = false)
{
    FVM_ExecutionWorkScope work(block->owner);
    FVM_Object *prev = 0;
    bool seen_first = first == 0;
    bool seen_last = last == 0;
    size_t count = 0;
    for (FVM_Object *line = field(block, BlockFirstLine).object; line;
        line = line_load(line, LineNext).object)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (++count > MaxLines || line->owner != block->owner || !line_record(line) ||
            line_load(line, LineBlock).object != block || line_load(line, LinePrev).object != prev)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (prefix && !seen_first && !core_name(line_load(line, LineValidity), "valid"))
        {
            return FVM_INVALID_ARGUMENT;
        }
        seen_first = seen_first || line == first;
        seen_last = seen_last || (seen_first && line == last);
        prev = line;
    }
    return seen_first && seen_last && prev == field(block, BlockLastLine).object ?
        FVM_OK : FVM_INVALID_ARGUMENT;
}

/* [GC:] EN: Recompute first invalid line using only already allocated records.
 * RU: Пересчитать первую недействительную строку по готовым записям. */
void first_invalid(FVM_Object *block)
{
    FVM_Object *line = field(block, BlockFirstLine).object;
    while (line && core_name(line_load(line, LineValidity), "valid"))
    {
        line = line_load(line, LineNext).object;
    }
    store(block, BlockInvalidLine, object(line));
}

/* [GC:] EN: Detach an already validated inclusive interval, invalidate its suffix.
 * RU: Отсоединить проверенный включительный интервал, инвалидировать его хвост. */
void detach(FVM_Object *block, FVM_Object *first, FVM_Object *last)
{
    FVM_Object *before = line_load(first, LinePrev).object;
    FVM_Object *after = line_load(last, LineNext).object;
    if (before)
    {
        line_store(before, LineNext, object(after));
    }
    else
    {
        store(block, BlockFirstLine, object(after));
    }
    if (after)
    {
        line_store(after, LinePrev, object(before));
    }
    else
    {
        store(block, BlockLastLine, object(before));
    }
    for (FVM_Object *line = first; line != after;)
    {
        FVM_Object *next = line_load(line, LineNext).object;
        line_store(line, LineBlock, object(0));
        line_store(line, LinePrev, object(0));
        line_store(line, LineNext, object(0));
        line_store(line, LineValidity, label("invalid"));
        line = next;
    }
    for (FVM_Object *line = after; line; line = line_load(line, LineNext).object)
    {
        line_store(line, LineValidity, label("invalid"));
    }
    first_invalid(block);
}

/* [GC:] EN: Admit only configurations actually honored by the composer.
 * RU: Допускать только настройки, реально поддержанные компоновщиком. */
bool simple_block(FVM_Object *block)
{
    const FVM_Value justifier = field(block, BlockJustifier);
    return library_value_id(block->owner, justifier) == NativeSpaceJustifier &&
        core_name(load_slot(justifier.object, LibraryFirst + 1), "unjustified") &&
        !load_slot(justifier.object, LibraryFirst + 2).boolean &&
        core_name(field(block, BlockRotation), "rotate0") &&
        core_name(field(block, BlockBaseline), "roman") &&
        field(block, BlockBidi).number == 0 &&
        field(block, BlockScaling).boolean && field(block, BlockFont).type == FVM_VALUE_NULL;
}

/* EN: Own the detached outline on every return. RU: Владеть отдельным контуром при любом выходе. */
struct Layout
{
    FVM_FTELineLayout value; /* Detached snapshot / Независимый снимок. */
    FVM_FTEAtomTable *atoms; /* Detached atom table / Независимая таблица атомов. */


    /* EN: Prepare empty output storage. RU: Подготовить свободный выход. */
    Layout() : value(), atoms(0)
    {
    }


    /* EN: Destroy the owned path on return. RU: Освободить свой контур при выходе. */
    ~Layout()
    {
        fvm_fte_line_layout_dispose(&value);
        fvm_fte_atom_table_destroy(atoms);
    }

private:
    Layout(const Layout &);            /* Unique owner / Единственный владелец. */
    Layout &operator=(const Layout &); /* No copying / Без копирования. */
};

/* [GC:] EN: Prepare completely before updating the rooted chain.
 * RU: Полностью подготовить строку до обновления удерживаемой цепочки. */
FVM_Result create(FVM_Context *context, const FVM_AVM2Movie *movie, FVM_Object *block,
    FVM_Object *previous, double width, double offset, int fit, FVM_Value *out)
{
    FVM_ExecutionWorkScope work(context);
    FVM_Result status = validate_chain(block, previous, previous, true);
    if (status != FVM_OK)
    {
        return status;
    }
    if (previous && !core_name(line_load(previous, LineValidity), "valid"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t start = previous ? static_cast<size_t>(line_load(previous, LineBegin).number +
        line_load(previous, LineLength).number) : 0;
    const FVM_Value element = field(block, BlockContent);
    Layout layout;
    layout.value.outcome = FVM_FTE_LINE_COMPLETE;
    if (element.type != FVM_VALUE_NULL)
    {
        fvm_detail::vector<FVM_Value> values(1);
        FVM_ValueVectorRootScope roots(context, values);
        FVM_Object *leaf = 0;
        status = fvm_fte_layout_source(context, element.object, &values[0], &leaf);
        if (status != FVM_OK)
        {
            return status;
        }
        const FVM_Value &raw = values[0];
        if (raw.type != FVM_VALUE_NULL && fvm_value_string_size(&raw))
        {
            if (offset != 0 || !simple_block(block))
            {
                return FVM_UNSUPPORTED;
            }
            double stops[FVM_TEXT_LAYOUT_MAX_TAB_STOPS];
            size_t count = 0;
            status = read_fte_start_tabs(context, field(block, BlockTabs), stops,
                FVM_TEXT_LAYOUT_MAX_TAB_STOPS, count);
            if (status == FVM_OK)
            {
                status = fvm_fte_compose_line_start_tabs(context, movie, element.object, start,
                    width < 0 ? 0 : width, fit, stops, count, &layout.value, &layout.atoms);
            }
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    if (layout.value.outcome == FVM_FTE_LINE_INSUFFICIENT_WIDTH)
    {
        store(block, BlockCreationResult, label("insufficientWidth"));
        *out = object(0);
        return FVM_OK;
    }
    FVM_Value created = object(0);
    if (layout.value.outcome == FVM_FTE_LINE_SUCCESS)
    {
        layout.value.specified_width = width;
        status = make_fte_line(context, movie->library, layout.value, layout.atoms, created);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_ObjectRootScope root(context, created.object);
    FVM_Object *suffix = previous ? line_load(previous, LineNext).object : field(block, BlockFirstLine).object;
    if (suffix)
    {
        detach(block, suffix, field(block, BlockLastLine).object);
    }
    if (created.object)
    {
        line_store(created.object, LineBlock, object(block));
        line_store(created.object, LinePrev, object(previous));
        if (previous)
        {
            line_store(previous, LineNext, created);
        }
        else
        {
            store(block, BlockFirstLine, created);
        }
        store(block, BlockLastLine, created);
        store(block, BlockCreationResult, label(layout.value.advance > width ? "emergency" : "success"));
    }
    else
    {
        store(block, BlockCreationResult, label("complete"));
    }
    first_invalid(block);
    *out = created;
    return FVM_OK;
}
}

namespace fvm_avm2
{
/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
void invalidate_fte_block(FVM_Object *block)
{
    if (!block || !valid_block(block->owner, block))
    {
        return;
    }
    FVM_Object *first = field(block, BlockFirstLine).object;
    for (FVM_Object *line = first; line; line = line_load(line, LineNext).object)
    {
        line_store(line, LineValidity, label("invalid"));
    }
    store(block, BlockInvalidLine, object(first));
    store(block, BlockCreationResult, object(0));
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
void invalidate_fte_element(FVM_Object *element)
{
    while (element && content_parent(*element))
    {
        element = content_parent(*element);
    }
    if (element)
    {
        invalidate_fte_block(content_slot(*element, Block).object);
    }
}
}

/* [GC:] EN/RU: See fte_line_chain.h. / См. fte_line_chain.h. */
extern "C" FVM_Result fvm_fte_create_text_line(FVM_Context *context, const FVM_AVM2Movie *movie,
    FVM_Object *block, FVM_Object *previous, double width, double offset, int fit, FVM_Value *out)
{
    if (!valid_block(context, block) || !movie || movie->owner != context ||
        !movie->library || movie->library->owner != context || !out ||
        !(width >= -FVM_FTE_MAX_LINE_WIDTH && width <= FVM_FTE_MAX_LINE_WIDTH) ||
        !(offset >= -FVM_FTE_MAX_LINE_WIDTH && offset <= FVM_FTE_MAX_LINE_WIDTH) ||
        (fit != 0 && fit != 1) || (width < 0 && !fit))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        return create(context, movie, block, previous, width, offset, fit, out);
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

/* [GC:] EN/RU: See fte_line_chain.h. / См. fte_line_chain.h. */
extern "C" FVM_Result fvm_fte_release_lines(FVM_Context *context, FVM_Object *block,
    FVM_Object *first, FVM_Object *last)
{
    if (!valid_block(context, block) || !first || !last)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result status = validate_chain(block, first, last);
    if (status == FVM_OK)
    {
        detach(block, first, last);
    }
    return status;
}

/* [GC:] EN/RU: See fte_line_chain.h. / См. fte_line_chain.h. */
extern "C" FVM_Result fvm_fte_line_at_char(FVM_Context *context, FVM_Object *block, long index, FVM_Value *out)
try
{
    if (!valid_block(context, block) || !out || index < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    FVM_Result status = validate_chain(block, 0, 0);
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_Value element = field(block, BlockContent);
    if (element.type == FVM_VALUE_NULL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Object *leaf = 0;
    status = fvm_fte_layout_source(context, element.object, &values[0], &leaf);
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_Value &raw = values[0];
    size_t units = 0;
    if (raw.type != FVM_VALUE_NULL)
    {
        if (fvm_value_string_size(&raw) > 16384)
        {
            return FVM_UNSUPPORTED;
        }
        for (size_t i = 0; i < fvm_value_string_size(&raw); ++i)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
        }
        status = fvm_value_get_utf16(&raw, 0, 0, &units);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (static_cast<size_t>(index) >= units)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *found = 0;
    for (FVM_Object *line = field(block, BlockFirstLine).object; line; line = line_load(line, LineNext).object)
    {
        const double begin = line_load(line, LineBegin).number;
        if (core_name(line_load(line, LineValidity), "valid") &&
            index >= begin && index < begin + line_load(line, LineLength).number)
        {
            found = line;
            break;
        }
    }
    *out = object(found);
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


/* [GC:] EN/RU: Contract in fte_line_chain.h. / Контракт в fte_line_chain.h. */
extern "C" FVM_Result fvm_fte_set_line_validity(FVM_Context *context, FVM_Object *line, const FVM_Value *value)
try
{
    if (!context || !line || line->owner != context || !line_record(line) || !value ||
        value->type != FVM_VALUE_STRING || !value->string || core_name(*value, "possiblyInvalid"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value old = line_load(line, LineValidity);
    const bool freeze = core_name(*value, "static");
    if (core_name(old, "static") || (core_name(old, "invalid") && !freeze) ||
        (core_name(old, "possiblyInvalid") && core_name(*value, "valid")))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    FVM_Object *block = line_load(line, LineBlock).object;
    if (block)
    {
        if (!valid_block(context, block))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result status = validate_chain(block, line, line);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    else if (!freeze || line_load(line, LinePrev).object || line_load(line, LineNext).object)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t size = fvm_value_string_size(value);
    if (size > 16384)
    {
        return FVM_UNSUPPORTED;
    }
    for (size_t i = 0; i < size; ++i)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Value prepared = *value;
    const FVM_Result status = fvm_native_result(context, FVM_OK, &prepared);
    if (status != FVM_OK)
    {
        return status;
    }
    if (freeze)
    {
        if (block)
        {
            detach(block, line, line);
        }
        line_store(line, LineAtoms, object(0));
    }
    line_store(line, LineValidity, prepared);
    if (block && !freeze)
    {
        first_invalid(block);
    }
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
