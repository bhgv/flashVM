/* Copyright (c) 2026 bhgv
 * EN: Script-visible _focusrect and _soundbuftime state and conversions.
 * RU: Доступные скрипту параметры _focusrect и _soundbuftime и их преобразования.
 */
#include "movieclip_legacy_options.hpp"
#include "movieclip_legacy_options_constants.h"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "../avm1/coercion.hpp"
#include "../avm1/decimal.hpp"
#include "../avm1/display_property_ids.h"
#include "flashvm/execution.h"
#include "flashvm/property.h"

namespace
{


/* EN: Select legacy stage focus for SWF4–5 or a top-level clip in context.
 * RU: Выбрать фокус сцены для SWF4–5 или клипа верхнего уровня в контексте. */
bool stage_focus(const FVM_Context *context, FVM_Object *clip)
{
    return (context->swf_loaded && context->swf_info.version <= FVM_SWF_VERSION_5) ||
           !fvm_movieclip_storage::parent(clip);
}


/* EN: Store nullable focus on a nonroot clip. Absent storage means inherited policy.
 * RU: Записать допускающий null фокус дочернего клипа. Отсутствие означает наследование. */
FVM_Result write_clip_focus(FVM_Context *context, FVM_Object *data, const FVM_Value &input)
{
    const char *key = FVM_MOVIECLIP_FOCUS_RECT_KEY;
    if (input.type == FVM_VALUE_UNDEFINED || input.type == FVM_VALUE_NULL)
    {
        data->properties.erase(key);
        return FVM_OK;
    }
    bool enabled = false;
    FVM_Result status = fvm_avm1_boolean(context, input, &enabled);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value value;
    fvm_value_boolean(&value, enabled);
    try
    {
        data->properties[key] = value;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Wrapper for named focus reads from clip. The other callback operands are unused.
 * RU: Адаптер именованного чтения фокуса клипа. Остальные операнды не используются. */
FVM_Result focus_get(FVM_Context *c, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return fvm_movieclip_legacy_option_read(c, clip, FVM_AVM1_PROPERTY_FOCUS_RECT, out);
}


/* EN: Wrapper for named focus writes. Use the first input, if present, and return undefined.
 * RU: Адаптер именованной записи фокуса. Использовать первый аргумент и вернуть undefined. */
FVM_Result focus_set(FVM_Context *c, FVM_Object *clip, unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    return count ? fvm_movieclip_legacy_option_write(c, clip, FVM_AVM1_PROPERTY_FOCUS_RECT, args[0], false)
                 : FVM_OK;
}


/* EN: Wrapper for named sound-buffer reads from clip's context.
 * RU: Адаптер именованного чтения размера буфера из контекста клипа. */
FVM_Result sound_buffer_get(FVM_Context *c, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return fvm_movieclip_legacy_option_read(c, clip, FVM_AVM1_PROPERTY_SOUND_BUFFER_TIME, out);
}


/* EN: Wrapper for named sound-buffer writes. Use the first input, if present, and return undefined.
 * RU: Адаптер именованной записи буфера. Использовать первый аргумент и вернуть undefined. */
FVM_Result sound_buffer_set(
    FVM_Context *c, FVM_Object *clip, unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    return count ? fvm_movieclip_legacy_option_write(c, clip, FVM_AVM1_PROPERTY_SOUND_BUFFER_TIME, args[0], false)
                 : FVM_OK;
}


/* EN: Read the clip's angle in degrees through the canonical rotation property.
 * RU: Прочитать угол клипа в градусах через основное свойство вращения. */
FVM_Result rotate_get(FVM_Context *c, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    if (fvm_movieclip_is_class_prototype(clip))
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    return fvm_movieclip_get_action_property(c, clip, FVM_AVM1_PROPERTY_ROTATION, out);
}


/* EN: Coerce the borrowed first argument and set the same angle as _rotation.
 * RU: Преобразовать заимствованный первый аргумент и задать тот же угол, что _rotation. */
FVM_Result rotate_set(FVM_Context *c, FVM_Object *clip, unsigned int count, const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (!count || args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED ||
        fvm_movieclip_is_class_prototype(clip))
    {
        return FVM_OK;
    }
    double angle = 0;
    FVM_Result status = fvm_avm1_number(c, args, &angle);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value value;
    fvm_value_number(&value, angle);
    return fvm_movieclip_set_action_property(c, clip, FVM_AVM1_PROPERTY_ROTATION, value);
}


/* EN/RU: Map named properties to their stable callbacks / Связь свойств и ID функций. */
struct OptionAccessor
{
    const char *name;             /* Script name / Имя скрипта. */
    FVM_NativeFunction getter;   /* Read adapter / Адаптер чтения. */
    FVM_NativeFunction setter;   /* Write adapter / Адаптер записи. */
    unsigned long getter_id;     /* Read graph identity / ID чтения. */
    unsigned long setter_id;     /* Write graph identity / ID записи. */
};

const OptionAccessor options[] = {
    {"_focusrect", focus_get, focus_set, FVM_MOVIECLIP_FOCUS_RECT_GET_CALLBACK, FVM_MOVIECLIP_FOCUS_RECT_SET_CALLBACK},
    {"_soundbuftime", sound_buffer_get, sound_buffer_set,
     FVM_MOVIECLIP_SOUND_BUFFER_GET_CALLBACK, FVM_MOVIECLIP_SOUND_BUFFER_SET_CALLBACK},
    {"_rotate", rotate_get, rotate_set, FVM_MOVIECLIP_ROTATE_GET_CALLBACK, FVM_MOVIECLIP_ROTATE_SET_CALLBACK},
}; /* Canonical names and graph callback IDs / Канонические имена и ID обработчиков. */
}


/* [GC:] EN: Convert a rooted setting operand, preserving failed string parsing in SWF4.
 * RU: Преобразовать удерживаемое значение, сохранив ошибку разбора строки в SWF4. */
FVM_Result fvm_movieclip_option_number(FVM_Context *context, const FVM_Value &value, double &out)
{
    if (context->swf_loaded && context->swf_info.version < FVM_SWF_VERSION_5 && value.type == FVM_VALUE_STRING)
    {
        return fvm_avm1_decimal(value.string, fvm_string_size(value), true, &out);
    }
    return fvm_avm1_number(context, &value, &out);
}


/* EN/RU: See movieclip_legacy_options.hpp. / См. movieclip_legacy_options.hpp. */
FVM_Result fvm_movieclip_legacy_option_read(FVM_Context *c, FVM_Object *clip, unsigned int index, FVM_Value *out)
{
    if (!c || !clip || clip->owner != c || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    if (fvm_movieclip_is_class_prototype(clip))
    {
        return FVM_OK;
    }
    if (index == FVM_AVM1_PROPERTY_SOUND_BUFFER_TIME)
    {
        fvm_value_number(out, (double)c->avm1_sound_buffer_seconds);
        return FVM_OK;
    }
    if (stage_focus(c, clip))
    {
        if (c->swf_loaded && c->swf_info.version <= FVM_SWF_VERSION_5)
        {
            fvm_value_number(out, c->avm1_stage_focus_rect ? 1 : 0);
        }
        else
        {
            fvm_value_boolean(out, c->avm1_stage_focus_rect);
        }
        return FVM_OK;
    }
    FVM_Object *data = 0;
    FVM_Result status = fvm_movieclip_storage::state(clip, data);
    if (status != FVM_OK)
    {
        return status;
    }
    try
    {
        fvm_movieclip_storage::Properties::const_iterator value =
            data->properties.find(FVM_MOVIECLIP_FOCUS_RECT_KEY);
        if (value != data->properties.end())
        {
            *out = value->second;
        }
        else
        {
            out->type = FVM_VALUE_NULL;
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See movieclip_legacy_options.hpp. / См. movieclip_legacy_options.hpp. */
FVM_Result fvm_movieclip_legacy_option_write(
    FVM_Context *c, FVM_Object *clip, unsigned int index, const FVM_Value &input, bool indexed)
{
    if (!c || !clip || clip->owner != c || fvm_validate_value(c, &input) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (fvm_movieclip_is_class_prototype(clip))
    {
        return FVM_OK;
    }
    if (index == FVM_AVM1_PROPERTY_FOCUS_RECT && !stage_focus(c, clip))
    {
        FVM_Object *data = 0;
        FVM_Result status = fvm_movieclip_storage::state(clip, data);
        return status == FVM_OK ? write_clip_focus(c, data, input) : status;
    }
    if (input.type == FVM_VALUE_NULL || input.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_OK;
    }
    double number = 0;
    FVM_Result status = FVM_OK;
    if (indexed || index == FVM_AVM1_PROPERTY_SOUND_BUFFER_TIME || input.type != FVM_VALUE_OBJECT)
    {
        status = fvm_movieclip_option_number(c, input, number);
    }
    if (status != FVM_OK || number != number)
    {
        return status;
    }
    if (index == FVM_AVM1_PROPERTY_FOCUS_RECT)
    {
        c->avm1_stage_focus_rect = number != 0;
        return FVM_OK;
    }
    FVM_Value value;
    fvm_value_number(&value, number);
    status = fvm_exec_to_number(c, 1, &value, &value);
    if (status == FVM_OK)
    {
        c->avm1_sound_buffer_seconds = (long)value.number;
    }
    return status;
}


/* EN/RU: See movieclip_legacy_options.hpp. / См. movieclip_legacy_options.hpp. */
void fvm_movieclip_bind_legacy_options(FVM_Object *prototype)
{
    for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); ++i)
    {
        const OptionAccessor &option = options[i];
        FVM_AccessorEntry accessor;
        accessor.getter = option.getter;
        accessor.setter = option.setter;
        prototype->accessors[option.name] = accessor;
        prototype->attributes[option.name] = FVM_PROPERTY_BUILTIN_FLAGS;
    }
}


/* EN/RU: See movieclip_legacy_options.hpp. / См. movieclip_legacy_options.hpp. */
unsigned long fvm_movieclip_legacy_option_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); ++i)
    {
        if (callback == options[i].getter)
        {
            return options[i].getter_id;
        }
        if (callback == options[i].setter)
        {
            return options[i].setter_id;
        }
    }
    return 0;
}


/* EN/RU: See movieclip_legacy_options.hpp. / См. movieclip_legacy_options.hpp. */
FVM_NativeFunction fvm_movieclip_legacy_option_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); ++i)
    {
        if (id == options[i].getter_id)
        {
            return options[i].getter;
        }
        if (id == options[i].setter_id)
        {
            return options[i].setter;
        }
    }
    return 0;
}
