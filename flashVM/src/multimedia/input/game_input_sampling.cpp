/* Copyright (c) 2026 bhgv
 * EN: Owner-local controller sampling, scheduling and frame change capture.
 * RU: Выборки, расписание и кадровые отметки контроллеров потока владельца.
 */
#include "../../core/runtime.hpp"
#include "../../core/game_input_registry.hpp"
#include "game_input_storage.hpp"
#include <cfloat>
#include <cstring>

using namespace fvm_game_input;

namespace
{


/* EN: Validate all values before committing a snapshot; descriptor order.
 * RU: Проверить все значения до принятия снимка; порядок описаний. */
bool valid_values(const Device &device, unsigned int count, const double *values)
{
    if (count != device.info.control_count || (count && !values))
    {
        return false;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        const FVM_GameInputControlInfo &control = device.controls[i];
        if (!(values[i] >= control.minimum && values[i] <= control.maximum))
        {
            return false;
        }
    }
    return true;
}


/* EN: Commit a validated snapshot; changes remain sticky until frame capture.
 * RU: Принять проверенный снимок; изменения сохраняются до границы кадра. */
void accept(Device &device, const double *values)
{
    for (unsigned int i = 0; i < device.info.control_count; ++i)
    {
        if (device.controls[i].value != values[i])
        {
            device.dirty[i] = true;
        }
        device.controls[i].value = values[i];
    }
    cache_sample(device);
}
}


/* EN/RU: Contract/Договор — game_input_storage.hpp. */
void fvm_game_input::reset_sampling(Device &device)
{
    std::memset(device.dirty, 0, sizeof(device.dirty));
    std::memset(device.pending, 0, sizeof(device.pending));
    device.raw_pending = false;
    device.sample_seen = false;
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
void fvm_game_input_set_enabled(FVM_Context *context, FVM_GameInputHandle handle, bool enabled)
{
    Device *device = find(context->game_input_registry, handle);
    if (device && device->requested != enabled)
    {
        device->requested = enabled;
        reset_sampling(*device);
    }
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
FVM_Result fvm_game_input_set_interval(FVM_Context *context, FVM_GameInputHandle handle, unsigned long milliseconds)
{
    if (milliseconds > FVM_GAME_INPUT_MAX_INTERVAL_MS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Device *device = find(context->game_input_registry, handle);
    if (!device || !device->requested || !device->readable)
    {
        return FVM_UNSUPPORTED;
    }
    if (device->interval != milliseconds)
    {
        device->interval = milliseconds;
        device->raw_pending = false;
        device->sample_seen = false;
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
void fvm_game_input_clear_changes(FVM_Context *context, FVM_GameInputHandle handle)
{
    Device *device = find(context->game_input_registry, handle);
    if (device)
    {
        std::memset(device->dirty, 0, sizeof(device->dirty));
        std::memset(device->pending, 0, sizeof(device->pending));
    }
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
unsigned int fvm_game_input_frame_changes(FVM_Context *context, FVM_GameInputHandle *handles)
{
    FVM_GameInputRegistry *registry = context->game_input_registry;
    if (!registry || !registry->available)
    {
        return 0;
    }
    unsigned int count = 0;
    for (unsigned int i = 0; i < registry->count; ++i)
    {
        Device &device = registry->devices[i];
        /* EN: Capture the newest frame-mode offer before freezing dirty flags.
         * RU: Принять последнее предложение кадра до фиксации отметок. */
        if (device.raw_pending)
        {
            device.raw_pending = false;
            if (device.requested && device.readable)
            {
                accept(device, device.raw);
            }
        }
        bool any = false;
        for (unsigned int j = 0; j < device.info.control_count; ++j)
        {
            device.pending[j] = device.pending[j] || device.dirty[j];
            device.dirty[j] = false;
            any = any || device.pending[j];
        }
        if (any)
        {
            handles[count++] = device.info.handle;
        }
    }
    return count;
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
bool fvm_game_input_take_change(FVM_Context *context, FVM_GameInputHandle handle, unsigned int index)
{
    Device *device = find(context->game_input_registry, handle);
    if (!device || index >= device->info.control_count || !device->pending[index])
    {
        return false;
    }
    device->pending[index] = false;
    return true;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_publish(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int count, const double *values)
{
    if (!usable(context) || !handle || (count && !values))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Device *device = find(context->game_input_registry, handle);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    if (!device->readable)
    {
        return FVM_UNSUPPORTED;
    }
    if (!valid_values(*device, count, values))
    {
        return FVM_INVALID_ARGUMENT;
    }
    device->raw_pending = false;
    accept(*device, values);
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_get_sampling(FVM_Context *context, FVM_GameInputHandle handle,
    int *enabled, unsigned long *interval)
{
    if (!usable(context) || !handle || !enabled || !interval)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Device *device = find(context->game_input_registry, handle);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    *enabled = device->requested && device->readable ? 1 : 0;
    *interval = device->interval;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input.h. */
extern "C" FVM_Result fvm_game_input_offer(FVM_Context *context, FVM_GameInputHandle handle,
    double milliseconds, unsigned int count, const double *values)
{
    if (!usable(context) || !handle || (count && !values) || !(milliseconds >= 0.0 && milliseconds <= DBL_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Device *device = find(context->game_input_registry, handle);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    if (!device->readable || !device->requested)
    {
        return FVM_UNSUPPORTED;
    }
    if (!valid_values(*device, count, values) || (device->clock_seen && milliseconds < device->last_offer))
    {
        return FVM_INVALID_ARGUMENT;
    }
    device->clock_seen = true;
    device->last_offer = milliseconds;
    if (!device->interval)
    {
        if (count)
        {
            std::memcpy(device->raw, values, count * sizeof(*values));
        }
        device->raw_pending = true;
    }
    else if (!device->sample_seen || milliseconds - device->last_sample >= device->interval)
    {
        accept(*device, values);
        device->last_sample = milliseconds;
        device->sample_seen = true;
    }
    return FVM_OK;
}
