/* Copyright (c) 2026 bhgv
 * EN: Decode legacy and conditional buttons with four independent visual states.
 * RU: Разбор обычных и условных кнопок с четырьмя независимыми состояниями.
 */
#include "button.hpp"
#include "button_constants.h"
#include "display_filters.hpp"
#include "format_constants.h"
#include "geometry.hpp"
#include "flashvm/avm1.h"

namespace
{


/* EN: Validate a bounded AVM1 block and retain its location in the original file.
 * RU: Проверить ограниченный блок AVM1 и сохранить его положение в файле. */
FVM_Result add_action(FVM_SWFButton &button, const unsigned char *source, const FVM_SWFButtonAction &action)
{
    if (!action.size || action.size > FVM_SWF_BUTTON_ACTION_BYTES ||
        button.actions.size() >= FVM_SWF_BUTTON_MAX_RECORDS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_AVM1Info info;
    info.struct_size = sizeof(info);
    const FVM_Result result = fvm_avm1_inspect_block(source + action.offset, action.size, &info);
    if (result == FVM_OK)
    {
        button.actions.push_back(action);
    }
    return result;
}


/* EN: Decode matrix, color and optional Flash 8 effects of one child.
 * RU: Прочитать матрицу, цвет и необязательные эффекты Flash 8 одного элемента. */
FVM_Result record(FVM_SWFReader &reader, const unsigned char *local, unsigned flags,
    bool extended, unsigned version, FVM_SWFPlacement &placement)
{
    unsigned allowed = FVM_SWF_BUTTON_STATES;
    if (extended && version >= FVM_SWF_VERSION_8)
    {
        allowed |= FVM_SWF_BUTTON_FILTER | FVM_SWF_BUTTON_BLEND;
    }
    if ((flags & ~allowed) || !(flags & FVM_SWF_BUTTON_STATES))
    {
        return FVM_INVALID_ARGUMENT;
    }
    placement.tag = FVM_SWF_TAG_PLACE_OBJECT2;
    placement.flags = FVM_SWF_PLACE_CHARACTER | FVM_SWF_PLACE_MATRIX;
    placement.character = (unsigned)reader.integer(2);
    placement.depth = (unsigned)reader.integer(2);
    if (!placement.depth || !fvm_swf_read_matrix(reader, placement.matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (extended)
    {
        placement.flags |= FVM_SWF_PLACE_COLOR;
        if (!fvm_swf_read_color(reader, true, placement.color))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (flags & FVM_SWF_BUTTON_FILTER)
    {
        const size_t start = reader.position();
        fvm_detail::vector<FVM_DisplayFilter> checked;
        const FVM_Result result = fvm_swf_read_filters(reader, checked);
        if (result != FVM_OK)
        {
            return result;
        }
        if (reader.position() - start > FVM_FILTER_MAX_LIST_BYTES)
        {
            return FVM_UNSUPPORTED;
        }
        placement.effect_flags |= FVM_SWF_PLACE3_FILTERS;
        placement.filter_wire.assign(local + start, local + reader.position());
    }
    if (flags & FVM_SWF_BUTTON_BLEND)
    {
        placement.effect_flags |= FVM_SWF_PLACE3_BLEND;
        placement.blend_mode = (unsigned)reader.integer(1);
        if (placement.blend_mode > FVM_BLEND_HARDLIGHT)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Walk child records to their terminating zero and validate unique depths per state.
 * RU: Прочитать элементы до нулевой записи и проверить глубины каждого состояния. */
FVM_Result records(FVM_SWFReader &reader, const unsigned char *local, bool extended, unsigned version,
    const fvm_detail::map<unsigned long, bool> &known, FVM_SWFButton &button)
{
    fvm_detail::map<unsigned long, unsigned> depths;
    for (;;)
    {
        const unsigned flags = (unsigned)reader.integer(1);
        if (!reader.good())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!flags)
        {
            return button.records.empty() ? FVM_INVALID_ARGUMENT : FVM_OK;
        }
        if (button.records.size() >= FVM_SWF_BUTTON_MAX_RECORDS)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_SWFButtonRecord part;
        part.states = flags & FVM_SWF_BUTTON_STATES;
        const FVM_Result result = record(reader, local, flags, extended, version, part.placement);
        if (result != FVM_OK)
        {
            return result;
        }
        const fvm_detail::map<unsigned long, bool>::const_iterator symbol = known.find(part.placement.character);
        if (symbol == known.end() || !symbol->second || (depths[part.placement.depth] & part.states))
        {
            return FVM_INVALID_ARGUMENT;
        }
        depths[part.placement.depth] |= part.states;
        part.placement.token = (unsigned long)button.records.size() + 1;
        button.records.push_back(part);
    }
}


/* EN: Check ActionOffset and each CondActionSize relative to its own offset field.
 * RU: Проверить ActionOffset и каждый CondActionSize от начала его поля. */
FVM_Result actions(FVM_SWFReader &reader, const unsigned char *source, size_t offset, size_t size,
    unsigned version, FVM_SWFButton &button)
{
    bool more = true;
    while (more)
    {
        const size_t start = reader.position();
        const size_t span = (size_t)reader.integer(2);
        const unsigned flags = (unsigned)reader.integer(2);
        const size_t end = span ? start + span : size;
        if (!reader.good() || !flags || end > size || end <= reader.position())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_SWFButtonAction action = {flags & FVM_SWF_BUTTON_TRANSITIONS, flags >> FVM_SWF_BUTTON_KEY_SHIFT,
            offset + reader.position(), end - reader.position()};
        if (action.key && version < FVM_SWF_VERSION_4)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = add_action(button, source, action);
        if (result != FVM_OK || !reader.skip(action.size))
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
        more = span != 0;
    }
    return reader.finished() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Apply RGB transforms to legacy button records in file order. reader
 * starts after id. Invalid input leaves the dictionary unchanged.
 * RU: Применить RGB-преобразования к обычной кнопке в порядке записей.
 * reader стоит после id. При повреждении словарь остаётся прежним. */
FVM_Result legacy_color(FVM_SWFButtonResources &resources, unsigned id, unsigned version, FVM_SWFReader &reader)
{
    fvm_detail::map<unsigned long, FVM_SWFButton>::iterator found = resources.buttons.find(id);
    if (version < FVM_SWF_VERSION_2 || found == resources.buttons.end() ||
        (found->second.records.front().placement.flags & FVM_SWF_PLACE_COLOR))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<FVM_SWFButtonRecord> &records = found->second.records;
    fvm_detail::vector<FVM_SWFColorTransform> colors;
    do
    {
        FVM_SWFColorTransform color;
        if (colors.size() == records.size() || !fvm_swf_read_color(reader, false, color))
        {
            return FVM_INVALID_ARGUMENT;
        }
        colors.push_back(color);
    }
    while (!reader.finished());
    for (size_t i = 0; i < colors.size(); ++i)
    {
        records[i].placement.color = colors[i];
        records[i].placement.flags |= FVM_SWF_PLACE_COLOR;
    }
    return FVM_OK;
}


/* EN: Require an empty action list after the final visual record.
 * RU: Потребовать пустой список действий после последней записи состояния. */
FVM_Result action_end(FVM_SWFReader &reader, size_t size)
{
    if (reader.finished())
    {
        return FVM_INVALID_ARGUMENT;
    }
    return size - reader.position() == 1 && reader.integer(1) == FVM_SWF_BUTTON_ACTION_END ?
        FVM_OK : FVM_UNSUPPORTED;
}
}


/* EN/RU: See button.hpp. / См. button.hpp. */
FVM_Result fvm_swf_check_legacy_button(const unsigned char *data, size_t size)
{
    FVM_SWFReader reader(data, size);
    if (!reader.integer(2))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t count = 0; ; ++count)
    {
        const unsigned flags = (unsigned)reader.integer(1);
        if (!reader.good())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!flags)
        {
            return count ? action_end(reader, size) : FVM_INVALID_ARGUMENT;
        }
        if (count == FVM_SWF_BUTTON_MAX_RECORDS)
        {
            return FVM_UNSUPPORTED;
        }
        FVM_SWFPlacement placement;
        const FVM_Result result = record(reader, data, flags, false, FVM_SWF_VERSION_9, placement);
        if (result != FVM_OK)
        {
            return result;
        }
    }
}


/* EN/RU: See button.hpp. / См. button.hpp. */
FVM_Result fvm_swf_button_tag(FVM_SWFButtonResources &resources, fvm_detail::map<unsigned long, bool> &known,
    const unsigned char *source, size_t offset, size_t size, unsigned tag, unsigned version, bool avm2)
{
    FVM_SWFReader reader(source + offset, size);
    const unsigned id = (unsigned)reader.integer(2);
    if (!reader.good() || !id)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_DEFINE_BUTTON_CXFORM)
    {
        return legacy_color(resources, id, version, reader);
    }
    const fvm_detail::map<unsigned long, bool>::const_iterator existing = known.find(id);
    if (tag == FVM_SWF_SCALING_GRID)
    {
        FVM_PathBounds grid;
        if (version < FVM_SWF_VERSION_8 || existing == known.end() || !existing->second ||
            resources.grids.find(id) != resources.grids.end() ||
            !fvm_swf_read_rect(reader, grid) || !reader.finished())
        {
            return FVM_INVALID_ARGUMENT;
        }
        resources.grids[id] = grid;
        return FVM_OK;
    }
    const bool extended = tag == FVM_SWF_DEFINE_BUTTON2;
    if (existing != known.end() || (extended && version < FVM_SWF_VERSION_3))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFButton button;
    button.id = id;
    size_t action_offset = 0;
    if (extended)
    {
        const unsigned flags = (unsigned)reader.integer(1);
        const size_t start = reader.position();
        const size_t relative = (size_t)reader.integer(2);
        if (!reader.good() || (flags & ~FVM_SWF_BUTTON_MENU) || relative > size - start)
        {
            return FVM_INVALID_ARGUMENT;
        }
        button.menu = (flags & FVM_SWF_BUTTON_MENU) != 0;
        action_offset = relative ? start + relative : 0;
    }

    FVM_Result result = records(reader, source + offset, extended, version, known, button);
    if (result != FVM_OK)
    {
        return result;
    }
    if (extended && action_offset)
    {
        if (avm2)
        {
            return FVM_UNSUPPORTED;
        }
        result = reader.position() == action_offset ? actions(reader, source, offset, size, version, button) :
            FVM_INVALID_ARGUMENT;
    }
    else if (!extended && avm2)
    {
        result = action_end(reader, size);
    }
    else if (!extended && reader.position() < size)
    {
        const FVM_SWFButtonAction action = {FVM_SWF_BUTTON_RELEASE, 0,
            offset + reader.position(), size - reader.position()};
        result = add_action(button, source, action);
    }
    else if (!reader.finished())
    {
        result = FVM_INVALID_ARGUMENT;
    }
    if (result == FVM_OK)
    {
        resources.buttons[id] = button;
        known[id] = true;
    }
    return result;
}
