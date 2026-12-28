/* Copyright (c) 2026 bhgv
 * EN: Classic Stage properties, resize listeners and viewport geometry for AVM1 hosts.
 * RU: Классические свойства Stage, слушатели размеров и геометрия области для хостов AVM1.
 */
#include "stage_avm1.hpp"
#include "broadcaster.hpp"
#include "../avm2/events.hpp"
#include "../core/optional_method.hpp"
#include "flashvm/execution.h"
#include "flashvm/property.h"
#include "flashvm/swf.h"
#include <cstring>

namespace
{
const unsigned int member_version = 0x0080U; /* Native Stage members become visible in SWF6. */

const char *const modes[] = {"showAll", "noBorder", "exactFit", "noScale"}; /* Indexed by FVM_StageScaleMode. */


struct Alignment
{
    const char *name; /* Canonical AVM1 align value. */
    double x;        /* Fraction of unused horizontal extent before the frame. */
    double y;        /* Fraction of unused vertical extent before the frame. */
};

const Alignment alignments[] = {{ "", 0.5, 0.5 }, { "T", 0.5, 0 }, { "B", 0.5, 1 },
    { "L", 0, 0.5 }, { "R", 1, 0.5 }, { "TL", 0, 0 }, { "TR", 1, 0 }, { "BL", 0, 1 },
    { "BR", 1, 1 }}; /* Supported alignment spellings and normalized anchors. */


struct Property
{
    const char *name; /* ActionScript property name. */
    bool writable;   /* Whether assignment changes Stage policy. */
};

const Property properties[] = {{ "width", false }, { "height", false }, { "scaleMode", true },
    { "align", true }, { "showMenu", true }}; /* Descriptor indices correspond to PropertyIndex. */

enum PropertyIndex
{
    Width,    /* Read the horizontal extent. */
    Height,   /* Read the vertical extent. */
    Scale,    /* Read or set the scaling mode. */
    Align,    /* Read or set frame placement. */
    ShowMenu  /* Read or set context-menu preference. */
};

PropertyIndex indices[] = {Width, Height, Scale, Align, ShowMenu}; /* Stable native accessor descriptors. */


/* EN: Compare a counted script string to a canonical value, including length.
 * RU: Сравнить строку скрипта с каноническим значением с учётом длины. */
bool matches(const FVM_Value &text, const char *value)
{
    const size_t length = std::strlen(value);
    return fvm_value_string_size(&text) == length && !std::memcmp(text.string, value, length);
}


/* EN: Read Stage's dimensions from the host or the SWF RECT, in logical pixels.
 * RU: Прочитать размер Stage из области хоста или RECT ролика в логических пикселях. */
double extent(FVM_Context *c, bool horizontal)
{
    const unsigned int host = horizontal ? c->stage_view_width : c->stage_view_height;
    if (host && (c->stage_scale_mode == FVM_STAGE_NO_SCALE || !c->swf_loaded))
    {
        return host;
    }
    FVM_SWFStageBounds bounds;
    bounds.struct_size = sizeof(bounds);
    if (fvm_swf_stage_bounds(c, &bounds) != FVM_OK)
    {
        return host;
    }
    const double twips = horizontal ? (double)bounds.x_max - bounds.x_min : (double)bounds.y_max - bounds.y_min;
    return twips / FVM_SWF_TWIPS_PER_PIXEL;
}


/* EN: Write the selected Stage property to out. Receiver and argument list are unused.
 * RU: Вернуть выбранное свойство Stage в out. Получатель и список аргументов не используются. */
FVM_Result read(FVM_Context *c, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *data)
{
    switch (*static_cast<const PropertyIndex *>(data))
    {
    case Width:
        fvm_value_number(out, extent(c, true));
        return FVM_OK;
    case Height:
        fvm_value_number(out, extent(c, false));
        return FVM_OK;
    case Scale:
        return fvm_value_string(out, modes[c->stage_scale_mode]);
    case Align:
        return fvm_value_string(out, alignments[c->stage_align].name);
    case ShowMenu:
        fvm_value_boolean(out, c->stage_show_menu);
        return FVM_OK;
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Coerce the assigned value with AVM1 rules and apply it to the owner context.
 * RU: Преобразовать присваиваемое значение по правилам AVM1 и применить его к контексту. */
FVM_Result write(FVM_Context *c, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *out, void *data)
{
    if (count != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    FVM_Value value;
    const PropertyIndex property = *static_cast<const PropertyIndex *>(data);
    if (property == ShowMenu)
    {
        const FVM_Result result = fvm_exec_to_boolean(c, args, &value);
        if (result == FVM_OK)
        {
            c->stage_show_menu = value.boolean != 0;
        }
        return result;
    }
    const FVM_Result result = fvm_exec_to_string(c, args, &value);
    if (result != FVM_OK)
    {
        return result;
    }
    if (property == Scale)
    {
        for (unsigned int i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i)
        {
            if (matches(value, modes[i]))
            {
                c->stage_scale_mode = static_cast<FVM_StageScaleMode>(i);
                break;
            }
        }
    }
    else
    {
        c->stage_align = 0;
        for (unsigned int i = 1; i < sizeof(alignments) / sizeof(alignments[0]); ++i)
        {
            if (matches(value, alignments[i].name))
            {
                c->stage_align = i;
                break;
            }
        }
    }
    return FVM_OK;
}


/* EN: Test whether a viewport call is allowed during the current context lifecycle phase.
 * RU: Проверить, допустима ли операция с областью в текущей фазе жизни контекста. */
bool usable(const FVM_Context *c)
{
    return c && !c->destroying && !c->gc_collecting && !c->gc_releasing;
}
} // namespace


/* EN/RU: Contract/Договор — stage_avm1.hpp. */
double fvm_stage_logical_extent(FVM_Context *context, bool horizontal)
{
    return extent(context, horizontal);
}


/* EN/RU: See stage_avm1.hpp. / См. stage_avm1.hpp. */
FVM_Result fvm_prepare_avm1_stage(FVM_Context *c, FVM_Object *stage, FVM_Object *object_prototype)
{
    const FVM_Result result = fvm_broadcaster_prepare(c, stage);
    if (result != FVM_OK)
    {
        return result;
    }
    stage->prototype = object_prototype;
    for (fvm_detail::map<fvm_detail::string, unsigned int>::iterator i = stage->attributes.begin();
         i != stage->attributes.end(); ++i)
    {
        i->second |= member_version;
    }
    for (unsigned int i = 0; i < sizeof(properties) / sizeof(properties[0]); ++i)
    {
        const Property &property = properties[i];
        FVM_AccessorEntry entry;
        entry.getter = read;
        entry.setter = property.writable ? write : 0;
        entry.userdata = indices + i;
        stage->accessors[property.name] = entry;
        stage->attributes[property.name] = FVM_PROPERTY_BUILTIN_FLAGS | member_version;
        if (!property.writable)
        {
            stage->attributes[property.name] |= FVM_PROPERTY_READ_ONLY;
        }
    }
    return FVM_OK;
}


/* EN/RU: See flashvm/stage.h. / См. flashvm/stage.h. */
extern "C" FVM_Result fvm_stage_set_viewport(FVM_Context *c, unsigned int width, unsigned int height)
{
    if (!usable(c) || !width || !height || c->stage_dispatching_resize)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool changed = c->stage_view_width && (c->stage_view_width != width || c->stage_view_height != height);
    c->stage_view_width = width;
    c->stage_view_height = height;
    if (!changed || c->stage_scale_mode != FVM_STAGE_NO_SCALE || !c->standard_library ||
        (c->swf_loaded && c->swf_info.version < FVM_SWF_VERSION_6))
    {
        return FVM_OK;
    }
    FVM_Value stage;
    FVM_Result result = fvm_get_global(c, "Stage", &stage);
    if (result != FVM_OK || stage.type != FVM_VALUE_OBJECT)
    {
        return result;
    }
    FVM_Value name;
    fvm_value_string(&name, "onResize");
    c->stage_dispatching_resize = true;
    result = fvm_object_call_optional_args(c, stage.object, "broadcastMessage", 1, &name);
    if (result == FVM_OK)
    {
        result = fvm_avm2::stage_resize_event(c);
    }
    c->stage_dispatching_resize = false;
    return result;
}


/* EN/RU: See flashvm/stage.h. / См. flashvm/stage.h. */
extern "C" FVM_Result fvm_stage_get_layout(FVM_Context *c, unsigned int frame_width, unsigned int frame_height,
    unsigned int width, unsigned int height, FVM_StageLayout *out)
{
    if (!usable(c) || !frame_width || !frame_height || !width || !height || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double x = (double)width / frame_width;
    const double y = (double)height / frame_height;
    FVM_StageLayout layout;
    layout.scale_x = x;
    layout.scale_y = y;
    switch (c->stage_scale_mode)
    {
    case FVM_STAGE_SHOW_ALL:
        layout.scale_x = layout.scale_y = x < y ? x : y;
        break;
    case FVM_STAGE_NO_BORDER:
        layout.scale_x = layout.scale_y = x > y ? x : y;
        break;
    case FVM_STAGE_NO_SCALE:
        layout.scale_x = layout.scale_y = 1;
        break;
    case FVM_STAGE_EXACT_FIT:
        break;
    }
    const Alignment &align = alignments[c->stage_align];
    layout.x = (width - frame_width * layout.scale_x) * align.x;
    layout.y = (height - frame_height * layout.scale_y) * align.y;
    layout.scale_mode = c->stage_scale_mode;
    layout.show_menu = c->stage_show_menu ? 1 : 0;
    *out = layout;
    return FVM_OK;
}
