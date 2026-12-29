/* Copyright (c) 2026 bhgv
 * [GC:] EN: FP11.8 GameInput polling, sealed traits and caller-sensitive admission.
 * RU: Опрос GameInput FP11.8, фиксированные трейты и допуск вызывающего.
 */
#include "game_input.hpp"
#include "game_input_events.hpp"
#include "game_input_cache.hpp"
#include "game_input_ids.h"
#include "game_input_objects.hpp"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/game_input_registry.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Recognize static versus instance methods without caller admission.
 * RU: Распознать статический/экземплярный метод без допуска вызывающего. */
bool method(GlobalNative id, bool instance, const FVM_Value &name)
{
    return (!instance && id == NativeGameInput && core_name(name, "getDeviceAt")) ||
        (instance && id == NativeGameInputDevice && (core_name(name, "getControlAt") ||
            game_input_cache_arity(name) != FVM_AVM2_NO_METHOD));
}


/* EN: Raise the existing sealed-trait error for a pre-FP11.8 caller.
 * RU: Возбудить существующую ошибку закрытого трейта для старого вызывающего. */
FVM_Result hidden(FVM_Context *context)
{
    return raise_error(context, NativeReferenceError, "GameInput requires FP11.8", FVM_AVM2_SEALED_READ_ERROR);
}


/* EN: Map numeric index outside the present device/control list to RangeError.
 * RU: Сопоставить индекс вне текущего списка устройств/контролов с RangeError. */
FVM_Result bad_index(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "GameInput index out of range", FVM_AVM2_GAME_INPUT_INDEX_ERROR);
}


/* EN: Disabled, unusable or removed devices cannot return a sample.
 * RU: Выключенное, недоступное или удалённое устройство не возвращает выборку. */
FVM_Result disabled(FVM_Context *context)
{
    return raise_error(context, NativeIOError, "GameInput device is disabled, unusable or removed", 0);
}


/* [GC:] EN: Read copied immutable descriptor fields even after disconnection,
 * but read live values only for an enabled, still-connected parent.
 * RU: Читать неизменяемые поля даже после отключения; live-значение только
 * у включённого и подключённого родителя. */
FVM_Result read_control(FVM_Object &control, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "id"))
    {
        out = load_slot(&control, GameControlId);
    }
    else if (core_name(name, "device"))
    {
        out = load_slot(&control, GameControlDevice);
    }
    else if (core_name(name, "minValue"))
    {
        out = load_slot(&control, GameControlMin);
    }
    else if (core_name(name, "maxValue"))
    {
        out = load_slot(&control, GameControlMax);
    }
    else if (core_name(name, "value"))
    {
        FVM_Object *device = load_object(&control, GameControlDevice);
        FVM_GameInputControlInfo info;
        info.struct_size = sizeof(info);
        if (!device || !game_device_enabled(*device) ||
            fvm_game_input_control_at(control.owner, game_device_handle(*device),
                static_cast<unsigned int>(load_slot(&control, GameControlIndex).number), &info) != FVM_OK)
        {
            return disabled(control.owner);
        }
        out = number(info.value);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* EN: Read device flags or immutable descriptor fields without calling script.
 * RU: Прочитать флаг и неизменяемые поля без вызова скрипта. */
FVM_Result read_device(FVM_Object &device, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "sampleInterval"))
    {
        out = load_slot(&device, GameDeviceInterval);
        return FVM_OK;
    }
    if (core_name(name, "enabled"))
    {
        fvm_value_boolean(&out, game_device_enabled(device));
        return FVM_OK;
    }
    if (core_name(name, "id"))
    {
        out = load_slot(&device, GameDeviceId);
    }
    else if (core_name(name, "name"))
    {
        out = load_slot(&device, GameDeviceName);
    }
    else if (core_name(name, "numControls"))
    {
        out = load_slot(&device, GameDeviceCount);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}
}


/* EN/RU: Contract/Договор — game_input.hpp. */
bool game_input_class(GlobalNative id)
{
    return id >= NativeGameInput && id <= NativeGameInputControl;
}


/* EN/RU: Contract/Договор — game_input.hpp. */
bool game_input_member(GlobalNative id, bool instance, const FVM_Value &name)
{
    if (method(id, instance, name))
    {
        return true;
    }
    if (!instance)
    {
        return (id == NativeGameInput && (core_name(name, "isSupported") || core_name(name, "numDevices"))) ||
            (id == NativeGameInputDevice && core_name(name, "MAX_BUFFER_SIZE"));
    }
    if (id == NativeGameInputDevice)
    {
        return core_name(name, "sampleInterval") || core_name(name, "enabled") || core_name(name, "id") || core_name(name, "name") || core_name(name, "numControls");
    }
    return id == NativeGameInputControl && (core_name(name, "device") || core_name(name, "id") ||
        core_name(name, "minValue") || core_name(name, "maxValue") || core_name(name, "value"));
}


/* EN/RU: Contract/Договор — game_input.hpp. */
bool game_input_admitted(FVM_Context *context)
{
    return caller_api_at_least(context, FVM_AVM2_API_FP11_8);
}


/* EN/RU: Contract/Договор — game_input.hpp. */
size_t game_input_arity(FVM_Context *context, GlobalNative id, bool instance, const FVM_Value &name)
{
    if (!game_input_admitted(context) || !method(id, instance, name))
    {
        return FVM_AVM2_NO_METHOD;
    }
    const size_t cache = instance && id == NativeGameInputDevice ? game_input_cache_arity(name) : FVM_AVM2_NO_METHOD;
    return cache == FVM_AVM2_NO_METHOD ? 1 : cache;
}


/* [GC:] EN/RU: Contract/Договор — game_input.hpp. */
FVM_Result construct_game_input(FVM_Context *context, GlobalNative id, size_t count, FVM_Value &out)
{
    if (!game_input_admitted(context))
    {
        return hidden(context);
    }
    if (id != NativeGameInput)
    {
        return raise_error(context, NativeArgumentError, "GameInputDevice and GameInputControl are native instances", FVM_AVM2_GAME_INPUT_CONSTRUCT_ERROR);
    }
    if (count)
    {
        return raise_error(context, NativeArgumentError, "GameInput takes no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const FVM_Result result = new_library_value(context, id, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, out.object);
    return observe_game_input(*out.object);
}


/* [GC:] EN/RU: Contract/Договор — game_input.hpp. */
FVM_Result read_game_input(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &name, FVM_Value &out)
{
    if (!game_input_member(id, instance, name))
    {
        return FVM_NOT_FOUND;
    }
    if (!game_input_admitted(context))
    {
        return hidden(context);
    }
    if (method(id, instance, name))
    {
        return FVM_NOT_FOUND;
    }
    if (instance)
    {
        return id == NativeGameInputDevice ? read_device(*receiver.object, name, out) :
            read_control(*receiver.object, name, out);
    }
    if (id == NativeGameInputDevice)
    {
        out = number(FVM_GAME_INPUT_MAX_CACHE_BYTES);
        return FVM_OK;
    }
    int supported;
    unsigned int count;
    const FVM_Result result = fvm_game_input_status(context, &supported, &count);
    if (result == FVM_OK)
    {
        if (core_name(name, "isSupported"))
        {
            fvm_value_boolean(&out, supported);
            return FVM_OK;
        }
        out = number(count);
    }
    return result;
}


/* [GC:] EN/RU: Contract/Договор — game_input.hpp. */
FVM_Result write_game_input(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &name, const FVM_Value &value)
{
    if (!game_input_member(id, instance, name))
    {
        return FVM_NOT_FOUND;
    }
    if (!game_input_admitted(context))
    {
        return raise_error(context, NativeReferenceError, "GameInput requires FP11.8", FVM_AVM2_SEALED_WRITE_ERROR);
    }
    if (instance && id == NativeGameInputDevice && core_name(name, "enabled"))
    {
        FVM_ObjectRootScope root(context, receiver.object);
        FVM_Value converted = value;
        const FVM_Result result = coerce(context, converted, BooleanType);
        if (result == FVM_OK)
        {
            FVM_GameInputDeviceInfo info;
            info.struct_size = sizeof(info);
            const bool connected = fvm_game_input_device_info(context, game_device_handle(*receiver.object), &info) == FVM_OK;
            const bool enabled = connected && converted.boolean;
            if (connected)
            {
                fvm_game_input_set_enabled(context, info.handle, enabled);
            }
            fvm_value_boolean(&receiver.object->indexed[GameDeviceEnabled], enabled);
        }
        return result;
    }
    if (instance && id == NativeGameInputDevice && core_name(name, "sampleInterval"))
    {
        FVM_ObjectRootScope root(context, receiver.object);
        FVM_Value converted = value;
        const FVM_Result result = coerce(context, converted, IntType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (converted.number < 0)
        {
            return bad_index(context);
        }
        if (!game_device_enabled(*receiver.object) ||
            fvm_game_input_set_interval(context, game_device_handle(*receiver.object),
                static_cast<unsigned long>(converted.number)) != FVM_OK)
        {
            return raise_error(context, NativeError, "GameInput sampleInterval requires an enabled device", 0);
        }
        receiver.object->indexed[GameDeviceInterval] = converted;
        return FVM_OK;
    }
    return raise_error(context, NativeReferenceError, "GameInput trait is read-only", FVM_AVM2_READ_ONLY_ERROR);
}


/* [GC:] EN/RU: Contract/Договор — game_input.hpp. */
FVM_Result call_game_input(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (!method(id, instance, name))
    {
        return FVM_NOT_FOUND;
    }
    if (!game_input_admitted(context))
    {
        return hidden(context);
    }
    if (instance && id == NativeGameInputDevice && game_input_cache_arity(name) != FVM_AVM2_NO_METHOD)
    {
        return call_game_input_cache(*receiver.object, name, count, args, out);
    }
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "GameInput index required", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_ObjectRootScope root(context, receiver.object);
    FVM_Value index = args[0];
    const FVM_Result converted = coerce(context, index, IntType);
    if (converted != FVM_OK)
    {
        return converted;
    }
    if (index.number < 0)
    {
        return bad_index(context);
    }
    const unsigned int pos = static_cast<unsigned int>(index.number);
    if (instance)
    {
        if (pos >= load_slot(receiver.object, GameDeviceCount).number)
        {
            return bad_index(context);
        }
        out = load_slot(receiver.object, GameDeviceControlFirst + pos);
        return FVM_OK;
    }
    FVM_GameInputDeviceInfo info;
    info.struct_size = sizeof(info);
    const FVM_Result result = fvm_game_input_device_at(context, pos, &info);
    return result == FVM_NOT_FOUND ? bad_index(context) :
        result == FVM_OK ? game_device_value(context, info, out) : result;
}
}
