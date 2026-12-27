/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native drawable FTE line with a managed immutable geometry snapshot.
 * RU: Нативная отображаемая строка FTE с управляемым неизменяемым снимком геометрии.
 */
#include "fte_line_display.hpp"
#include "loader_state.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/graphics_path.h"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
const char LineRecord[] = "__avm2_text_line";
const char *const Properties[] = {
    "textBlock", "previousLine", "nextLine", "validity", "textBlockBeginIndex",
    "rawTextLength", "specifiedWidth", "textWidth", "ascent", "descent",
    "textHeight", "hasTabs", "hasGraphicElement", "userData"
};

/* EN: Map public names to the fixed record, with separate natural width.
 * RU: Сопоставить публичные имена с записью; естественная ширина хранится отдельно. */
size_t property_slot(const FVM_Value &name)
{
    if (core_name(name, "unjustifiedTextWidth"))
    {
        return LineUnjustified;
    }
    for (size_t i = 0; i < LineAtoms; ++i)
    {
        if (core_name(name, Properties[i]))
        {
            return i;
        }
    }
    return LineSlots;
}
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
FVM_Object *line_record(FVM_Object *clip)
{
    FVM_Object *data = 0;
    FVM_Object *record = 0;
    if (!clip || display_role(clip) != NativeTextLine || state(clip, data) != FVM_OK ||
        private_object(data, LineRecord, record) != FVM_OK || !record || record->owner != clip->owner)
    {
        return 0;
    }
    return record;
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
FVM_Value line_load(FVM_Object *clip, LineSlot slot)
{
    FVM_Object *record = line_record(clip);
    return record ? load_slot(record, static_cast<unsigned long>(slot)) : object(0);
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
void line_store(FVM_Object *clip, LineSlot slot, const FVM_Value &value)
{
    FVM_Object *record = line_record(clip);
    if (record)
    {
        record->indexed[slot] = value;
    }
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
FVM_Result make_fte_line(FVM_Context *context, FVM_Object *library,
    const FVM_FTELineLayout &layout, const FVM_FTEAtomTable *atoms, FVM_Value &out)
{
    FVM_Value created;
    FVM_Result status = create_native_display(context, library, NativeTextLine, created);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, created.object);
    FVM_Object *record = 0;
    status = fvm_object_create(context, &record);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope record_root(context, record);
    for (size_t i = 0; i < LineSlots; ++i)
    {
        record->indexed[i] = object(0);
    }
    FVM_Value validity;
    fvm_value_string(&validity, "valid");
    record->indexed[LineValidity] = validity;
    record->indexed[LineBegin] = number(static_cast<double>(layout.begin));
    record->indexed[LineLength] = number(static_cast<double>(layout.length));
    record->indexed[LineSpecified] = number(layout.specified_width);
    record->indexed[LineAdvance] = number(layout.advance);
    record->indexed[LineUnjustified] = number(layout.unjustified_advance);
    record->indexed[LineAscent] = number(layout.ascent);
    record->indexed[LineDescent] = number(layout.descent);
    record->indexed[LineHeight] = number(layout.ascent + layout.descent);
    fvm_value_boolean(&record->indexed[LineTabs], layout.has_tabs);
    fvm_value_boolean(&record->indexed[LineGraphic], 0);
    FVM_Value packed;
    status = make_fte_atom_vector(context, atoms, packed);
    if (status != FVM_OK)
    {
        return status;
    }
    record->indexed[LineAtoms] = packed;
    FVM_Object *data = 0;
    status = state(created.object, data);
    if (status != FVM_OK)
    {
        return status;
    }
    data->properties[LineRecord] = object(record);
    for (size_t i = 0; status == FVM_OK && i < fvm_fte_line_paint_count(&layout); ++i)
    {
        FVM_FTEPaint paint;
        status = fvm_fte_line_paint(&layout, i, &paint);
        if (status != FVM_OK || !fvm_path_count(paint.path))
        {
            continue;
        }
        FVM_Value args[] = {number(paint.color), number(paint.alpha * 100.0)};
        FVM_Value ignored;
        status = call_native_pen(*created.object, "beginFill", 2, args, ignored);
        if (status == FVM_OK)
        {
            status = fvm_graphics_clip_append_path(context, created.object, paint.path,
                FVM_GRAPHICS_PATH_NONZERO);
        }
        if (status == FVM_OK)
        {
            status = call_native_pen(*created.object, "endFill", 0, 0, ignored);
        }
    }
    if (status == FVM_OK)
    {
        out = created;
    }
    return status;
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
bool fte_line_property(FVM_Object *clip, const FVM_Value &name)
{
    return clip && display_role(clip) == NativeTextLine &&
        (property_slot(name) != LineSlots || core_name(name, "atomCount"));
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
FVM_Result read_fte_line(FVM_Object *clip, const FVM_Value &name, FVM_Value &out)
{
    if (line_record(clip) && core_name(name, "atomCount"))
    {
        size_t count = 0;
        const FVM_Result status = fvm_fte_line_atom_count(clip->owner, clip, &count);
        if (status == FVM_UNSUPPORTED)
        {
            return raise_error(clip->owner, NativeError, "Static TextLine has no atom data", 0);
        }
        if (status == FVM_OK)
        {
            out = number(static_cast<double>(count));
        }
        return status;
    }
    const size_t slot = property_slot(name);
    if (slot == LineSlots || !line_record(clip))
    {
        return FVM_NOT_FOUND;
    }
    out = line_load(clip, static_cast<LineSlot>(slot));
    return FVM_OK;
}

/* [GC:] EN/RU: See fte_line_display.hpp. / См. fte_line_display.hpp. */
FVM_Result write_fte_line(FVM_Object *clip, const FVM_Value &name, const FVM_Value &value)
{
    if (!line_record(clip))
    {
        return FVM_NOT_FOUND;
    }
    const size_t slot = property_slot(name);
    if (slot == LineValidity)
    {
        FVM_Value converted = value;
        FVM_Result status = coerce(clip->owner, converted, StringType);
        if (status == FVM_OK)
        {
            status = fvm_fte_set_line_validity(clip->owner, clip, &converted);
        }
        if (status == FVM_INVALID_ARGUMENT)
        {
            return raise_error(clip->owner, NativeArgumentError, "Invalid TextLine validity transition", 2004);
        }
        if (status == FVM_UNSUPPORTED)
        {
            return raise_error(clip->owner, NativeError, "Unsupported TextLine validity label", 0);
        }
        return status;
    }
    if (slot == LineUserData)
    {
        line_store(clip, LineUserData, value);
        return FVM_OK;
    }
    if (slot != LineSlots || core_name(name, "atomCount") || core_name(name, "contextMenu") || core_name(name, "focusRect") ||
        core_name(name, "tabChildren") || core_name(name, "tabEnabled") || core_name(name, "tabIndex"))
    {
        return raise_error(clip->owner, NativeIllegalOperationError, "Read-only TextLine snapshot", 2181);
    }
    return FVM_NOT_FOUND;
}
}
