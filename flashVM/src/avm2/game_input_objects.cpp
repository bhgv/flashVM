/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep connected GameInput object identity and immutable descriptors.
 * RU: Сохранять идентичность живых GameInput и неизменяемые описания.
 */
#include "game_input_objects.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Copy a borrowed terminated UTF-8 label into context-owned storage,
 * then publish it in the already rooted object before another allocation.
 * RU: Копировать строку UTF-8 в хранилище контекста и опубликовать
 * в удерживаемом объекте до следующего выделения. */
FVM_Result store_label(FVM_Object &object, unsigned int slot, const char *label)
{
    FVM_Value text;
    const FVM_Result result = fvm_native_result(object.owner, fvm_value_string(&text, label), &text);
    if (result == FVM_OK)
    {
        object.indexed[slot] = text;
    }
    return result;
}


/* [GC:] EN: Create one rooted control from a copied descriptor and link its
 * device before publishing it in the device's private slot.
 * RU: Создать удерживаемый контрол из копии описания, связать с устройством
 * до публикации в закрытом поле устройства. */
FVM_Result add_control(FVM_Object &device, unsigned int index, const FVM_GameInputControlInfo &info)
{
    FVM_Value value;
    FVM_Result result = new_library_value(device.owner, NativeGameInputControl, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(device.owner, value.object);
    FVM_Object &control = *value.object;
    control.indexed[GameControlDevice] = object(&device);
    control.indexed[GameControlIndex] = number(index);
    control.indexed[GameControlMin] = number(info.minimum);
    control.indexed[GameControlMax] = number(info.maximum);
    result = store_label(control, GameControlId, info.id);
    if (result == FVM_OK)
    {
        device.indexed[GameDeviceControlFirst + index] = value;
    }
    return result;
}
}


/* EN/RU: Contract/Договор — game_input_objects.hpp. */
FVM_GameInputHandle game_device_handle(FVM_Object &device)
{
    return static_cast<FVM_GameInputHandle>(load_slot(&device, GameDeviceHandle).number);
}


/* EN/RU: Contract/Договор — game_input_objects.hpp. */
bool game_device_enabled(FVM_Object &device)
{
    int usable = 0;
    return load_slot(&device, GameDeviceEnabled).boolean &&
        fvm_game_input_get_usable(device.owner, game_device_handle(device), &usable) == FVM_OK && usable != 0;
}


/* [GC:] EN/RU: Contract/Договор — game_input_objects.hpp. */
FVM_Result game_device_value(FVM_Context *context, const FVM_GameInputDeviceInfo &info, FVM_Value &out)
{
    if (context->game_input_devices)
    {
        FVM_Object *existing = load_object(context->game_input_devices, info.handle);
        if (existing)
        {
            out = object(existing);
            return FVM_OK;
        }
    }
    FVM_Value value;
    FVM_Result result = new_library_value(context, NativeGameInputDevice, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, value.object);
    FVM_Object &device = *value.object;
    device.indexed[GameDeviceHandle] = number(info.handle);
    fvm_value_boolean(&device.indexed[GameDeviceEnabled], false);
    device.indexed[GameDeviceCount] = number(info.control_count);
    device.indexed[GameDeviceInterval] = number(0);
    result = store_label(device, GameDeviceId, info.id);
    if (result == FVM_OK)
    {
        result = store_label(device, GameDeviceName, info.name);
    }
    for (unsigned int i = 0; i < info.control_count && result == FVM_OK; ++i)
    {
        FVM_GameInputControlInfo control;
        control.struct_size = sizeof(control);
        result = fvm_game_input_control_at(context, info.handle, i, &control);
        if (result == FVM_OK)
        {
            result = add_control(device, i, control);
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!context->game_input_devices)
    {
        result = fvm_object_create(context, &context->game_input_devices);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    /* [GC:] EN: The cache is context-rooted; only a complete device is published.
     * RU: Кэш удерживается контекстом; публикуется только полное устройство. */
    context->game_input_devices->indexed[info.handle] = value;
    out = value;
    return FVM_OK;
}
}
