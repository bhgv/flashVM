/* Copyright (c) 2026 bhgv
 * EN: Expose stereo routing, volume and balance on a linked Sound.
 * RU: Предоставлять матрицу стерео, громкость и баланс связанного звука.
 */
#include "linked_sound_state.hpp"
#include "linked_sound_completion.hpp"
#include "../core/resource_kinds.h"
#include "flashvm/standard.h"

namespace fvm_linked_sound
{
namespace
{
using fvm_movieclip_storage::number;
using fvm_movieclip_storage::object;

const char *const names[] = {"ll", "lr", "rl", "rr"}; /* Stored AS2 names in native matrix order. */


/* EN: Convert a percentage to an exact bounded native integer.
 * RU: Преобразовать процент в точное целое с ограничением диапазона. */
int percentage(double value, int lower)
{
    return value != value ? 0 : value < lower ? lower : value > FVM_SCRIPT_SOUND_GAIN_MAX ?
        FVM_SCRIPT_SOUND_GAIN_MAX : static_cast<int>(value);
}


/* [GC:] EN: Publish fully converted values to the active native instance.
 * RU: Передать преобразованные значения активному нативному экземпляру. */
FVM_Result update(FVM_Context *context, FVM_Object *data)
{
    FVM_ScriptSoundRequest request = {};
    request.operation = FVM_SCRIPT_SOUND_TRANSFORM;
    request.instance = static_cast<unsigned long>(data->indexed[INSTANCE].number);
    copy_transform(data, request);
    return fvm_linked_sound_deliver(context, data->indexed[SOURCE].object, request);
}
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Object *sound_state(FVM_Object *self)
{
    return self && self->resource_kind == FVM_RESOURCE_LINKED_SOUND ? self->resource_result.object : 0;
}


/* EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
void copy_transform(FVM_Object *data, FVM_ScriptSoundRequest &request)
{
    request.volume = static_cast<int>(data->indexed[VOLUME].number);
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        request.transform[i] = static_cast<int>(data->indexed[MATRIX + i].number);
    }
}


/* EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result get_pan(FVM_Context *, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = sound_state(self);
    if (data)
    {
        const double left = data->indexed[MATRIX + FVM_SCRIPT_SOUND_LL].number;
        const double right = data->indexed[MATRIX + FVM_SCRIPT_SOUND_RR].number;
        const int limit = FVM_SCRIPT_SOUND_GAIN_MAX;
        *out = number(left != limit ? limit - left : right - limit);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result set_pan(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *)
{
    FVM_Object *data = sound_state(self);
    if (!data)
    {
        return FVM_OK;
    }
    double value = 0;
    const FVM_Result result = argc ? fvm_value_to_number(context, argv, &value) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    const int limit = FVM_SCRIPT_SOUND_GAIN_MAX;
    const int pan = percentage(value, -limit);
    data->indexed[MATRIX + FVM_SCRIPT_SOUND_LL] = number(pan > 0 ? limit - pan : limit);
    data->indexed[MATRIX + FVM_SCRIPT_SOUND_RR] = number(pan < 0 ? limit + pan : limit);
    data->indexed[MATRIX + FVM_SCRIPT_SOUND_LR] = number(0);
    data->indexed[MATRIX + FVM_SCRIPT_SOUND_RL] = number(0);
    return update(context, data);
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result set_volume(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *)
{
    FVM_Object *data = sound_state(self);
    if (!data)
    {
        return FVM_OK;
    }
    double value = 0;
    const FVM_Result result = argc ? fvm_value_to_number(context, argv, &value) : FVM_OK;
    if (result != FVM_OK)
    {
        return result;
    }
    data->indexed[VOLUME] = number(percentage(value, 0));
    return update(context, data);
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result get_transform(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = sound_state(self);
    if (!data)
    {
        return FVM_OK;
    }
    FVM_Object *copy = 0;
    const FVM_Result result = fvm_object_create(context, &copy);
    if (result == FVM_OK)
    {
        copy->prototype = context->object_builtin_prototype;
        for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
        {
            copy->properties[names[i]] = data->indexed[MATRIX + i];
        }
        *out = object(copy);
    }
    return result;
}


/* [GC:] EN/RU: See linked_sound_state.hpp. / См. linked_sound_state.hpp. */
FVM_Result set_transform(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv, FVM_Value *,
    void *)
{
    FVM_Object *data = sound_state(self);
    if (!data || !argc || argv->type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_ScriptSoundRequest request = {};
    copy_transform(data, request);
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        int present = 0;
        FVM_Result result = fvm_object_has_own(context, argv->object, names[i], &present);
        if (result == FVM_OK && present)
        {
            FVM_Value property;
            result = fvm_object_get(context, argv->object, names[i], &property);
            if (result == FVM_OK)
            {
                double scalar = 0;
                result = fvm_value_to_number(context, &property, &scalar);
                request.transform[i] = percentage(scalar, 0);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        data->indexed[MATRIX + i] = number(request.transform[i]);
    }
    return update(context, data);
}
}
