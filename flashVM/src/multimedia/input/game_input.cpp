/* Copyright (c) 2026 bhgv
 * EN: Bounded copied game controller state for owner-thread host adapters.
 * RU: Ограниченные копии состояния игровых контроллеров для адаптеров потока владельца.
 */
#include "../../gc/common/bulk_property_loss.hpp"
#include "../../core/runtime.hpp"
#include "../../core/game_input_registry.hpp"
#include "flashvm/game_input.h"
#include "flashvm/utf8.h"
#include "game_input_storage.hpp"
#include <cfloat>
#include <cstring>
#include <new>

namespace fvm_game_input
{


/* EN: Context and collector check; callers must hold the owning thread.
 * RU: Проверить контекст и GC; вызывающий обязан быть потоком владельца. */
bool usable(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing;
}


}

namespace
{
using namespace fvm_game_input;


/* EN: Validate a bounded terminated scalar UTF-8 label without reading beyond
 * its declared maximum buffer; copy canonical zero-padded bytes on success.
 * RU: Проверить строку UTF-8 в заданной границе и копировать с дополнением нулями. */
bool label(const char *text, char *out, size_t capacity, bool nonempty)
{
    if (!text)
    {
        return false;
    }
    size_t length = 0;
    while (length < capacity && text[length])
    {
        ++length;
    }
    if (length == capacity || (nonempty && !length) ||
        fvm_utf8_validate(text, length, 0) != FVM_UTF8_OK)
    {
        return false;
    }
    std::memset(out, 0, capacity);
    std::memcpy(out, text, length);
    return true;
}


/* EN: Closed finite interval, rejecting NaN and infinity before publication.
 * RU: Замкнутый конечный интервал, NaN и бесконечности отклоняются. */
bool finite(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX;
}


/* EN: Verify and copy descriptors, with no writes to the live registry.
 * RU: Проверить и копировать описания, не меняя живой реестр. */
bool copy_controls(Device &candidate, unsigned int count, const FVM_GameInputControlInfo *controls)
{
    if (count > FVM_GAME_INPUT_MAX_CONTROLS || (count && !controls))
    {
        return false;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        const FVM_GameInputControlInfo &input = controls[i];
        FVM_GameInputControlInfo &output = candidate.controls[i];
        if (input.struct_size != sizeof(input) || !finite(input.minimum) || !finite(input.maximum) ||
            !(input.value >= input.minimum && input.value <= input.maximum) ||
            !label(input.id, output.id, sizeof(output.id), true))
        {
            return false;
        }
        for (unsigned int j = 0; j < i; ++j)
        {
            if (!std::strcmp(candidate.controls[j].id, output.id))
            {
                return false;
            }
        }
        output.struct_size = sizeof(output);
        output.minimum = input.minimum;
        output.maximum = input.maximum;
        output.value = input.value;
    }
    candidate.info.control_count = count;
    return true;
}


}

namespace fvm_game_input
{


/* EN: Locate one still-connected token, not an enumeration index.
 * RU: Найти маркер живого подключения, а не индекс перечисления. */
Device *find(FVM_GameInputRegistry *registry, FVM_GameInputHandle handle)
{
    if (registry && registry->available && handle)
    {
        for (unsigned int i = 0; i < registry->count; ++i)
        {
            if (registry->devices[i].info.handle == handle)
            {
                return &registry->devices[i];
            }
        }
    }
    return 0;
}
}


using namespace fvm_game_input;


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
void fvm_game_input_cleanup(FVM_Context *context)
{
    if (context->game_input_registry)
    {
        for (unsigned int i = 0; i < context->game_input_registry->count; ++i)
        {
            release_cache(context->game_input_registry->devices[i]);
        }
    }
    delete context->game_input_registry;
    context->game_input_registry = 0;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_set_available(FVM_Context *context, int available)
{
    if (!usable(context) || (available != 0 && available != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (available && !context->game_input_registry)
    {
        context->game_input_registry = new (std::nothrow) FVM_GameInputRegistry;
        if (!context->game_input_registry)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    if (context->game_input_registry)
    {
        context->game_input_registry->available = available != 0;
        if (!available)
        {
            for (unsigned int i = 0; i < context->game_input_registry->count; ++i)
            {
                release_cache(context->game_input_registry->devices[i]);
            }
            context->game_input_registry->count = 0;
            /* [GC:] EN: Retire cached identities without callbacks.
             * RU: Удалить корни идентичностей без callback. */
            if (context->game_input_devices)
            {
                fvm_gc_clear_owned_table(context, context->game_input_devices->indexed);
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_status(FVM_Context *context, int *available, unsigned int *count)
{
    if (!usable(context) || !available || !count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_GameInputRegistry *registry = context->game_input_registry;
    *available = registry && registry->available ? 1 : 0;
    *count = *available ? registry->count : 0;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_attach(FVM_Context *context, const char *id, const char *name,
    unsigned int count, const FVM_GameInputControlInfo *controls, FVM_GameInputHandle *handle)
{
    if (!usable(context) || !handle)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GameInputRegistry *registry = context->game_input_registry;
    if (!registry || !registry->available)
    {
        return FVM_UNSUPPORTED;
    }
    if (registry->count == FVM_GAME_INPUT_MAX_DEVICES || registry->last == FVM_GAME_INPUT_MAX_HANDLE)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Device candidate;
    std::memset(&candidate, 0, sizeof(candidate));
    candidate.readable = true;
    candidate.info.struct_size = sizeof(candidate.info);
    if (!label(id, candidate.info.id, sizeof(candidate.info.id), true) ||
        !label(name, candidate.info.name, sizeof(candidate.info.name), false) ||
        !copy_controls(candidate, count, controls))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < registry->count; ++i)
    {
        if (!std::strcmp(registry->devices[i].info.id, candidate.info.id))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    candidate.info.handle = registry->last + 1;
    registry->devices[registry->count] = candidate;
    registry->last = candidate.info.handle;
    ++registry->count;
    *handle = candidate.info.handle;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_detach(FVM_Context *context, FVM_GameInputHandle handle)
{
    if (!usable(context) || !handle)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GameInputRegistry *registry = context->game_input_registry;
    Device *device = find(registry, handle);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    const unsigned int index = static_cast<unsigned int>(device - registry->devices);
    release_cache(*device);
    for (unsigned int i = index + 1; i < registry->count; ++i)
    {
        registry->devices[i - 1] = registry->devices[i];
    }
    --registry->count;
    registry->devices[registry->count].cache = 0;
    /* [GC:] EN: Existing guest references still retain their descriptors.
     * RU: Существующие гостевые ссылки сохраняют свои описания. */
    if (context->game_input_devices)
    {
        context->game_input_devices->indexed.erase(handle);
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_set_usable(FVM_Context *context, FVM_GameInputHandle handle, int readable)
{
    if (!usable(context) || !handle || (readable != 0 && readable != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Device *device = find(context->game_input_registry, handle);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    if (device->readable != (readable != 0))
    {
        device->readable = readable != 0;
        reset_sampling(*device);
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_get_usable(FVM_Context *context, FVM_GameInputHandle handle, int *out)
{
    if (!usable(context) || !handle || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Device *device = find(context->game_input_registry, handle);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->readable ? 1 : 0;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_device_at(FVM_Context *context, unsigned int index, FVM_GameInputDeviceInfo *out)
{
    if (!usable(context) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_GameInputRegistry *registry = context->game_input_registry;
    if (!registry || !registry->available || index >= registry->count)
    {
        return FVM_NOT_FOUND;
    }
    *out = registry->devices[index].info;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_device_info(FVM_Context *context, FVM_GameInputHandle handle, FVM_GameInputDeviceInfo *out)
{
    if (!usable(context) || !handle || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Device *device = find(context->game_input_registry, handle);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->info;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_control_at(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int index, FVM_GameInputControlInfo *out)
{
    if (!usable(context) || !handle || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Device *device = find(context->game_input_registry, handle);
    if (!device || index >= device->info.control_count)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->controls[index];
    return FVM_OK;
}
