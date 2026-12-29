/* Copyright (c) 2026 bhgv
 * EN: Bounded sample ring, token-owned and independent of the guest heap.
 * RU: Ограниченное кольцо выборок, принадлежащее маркеру вне гостевой кучи.
 */
#include "../../core/runtime.hpp"
#include "../../core/game_input_registry.hpp"
#include "game_input_storage.hpp"
#include <new>
#include <cstring>

namespace fvm_game_input
{


/* EN: Retain full rows for independent decoding even after ring overwrite.
 * RU: Хранить полные строки для независимого чтения после перезаписи кольца. */
struct Cache
{
    double *values; /* Owned capacity * width doubles / Собственный буфер. */
    unsigned int indices[FVM_GAME_INPUT_MAX_CONTROLS]; /* Descriptor order selection / Выбор индексов. */
    unsigned int capacity; /* Allocated sample rows / Ёмкость выборок. */
    unsigned int width; /* Values per row / Значений в выборке. */
    unsigned int count; /* Unread rows / Непрочитанные строки. */
    unsigned int next; /* Next row to write / Следующая строка записи. */
    bool active; /* Capture enabled / Захват включён. */


    /* EN: New empty ring; allocate the row buffer separately.
     * RU: Новое пустое кольцо; выделение строк отдельно. */
    Cache(unsigned int rows, unsigned int columns) : values(0), capacity(rows), width(columns),
        count(0), next(0), active(true)
    {
    }


    /* EN: Release row storage exactly once.
     * RU: Освободить память строк ровно один раз. */
    ~Cache()
    {
        delete[] values;
    }
  private:
    Cache(const Cache &);
    Cache &operator=(const Cache &);
};


/* EN/RU: Contract/Договор — game_input_storage.hpp. */
void release_cache(Device &device)
{
    delete device.cache;
    device.cache = 0;
}


/* EN/RU: Contract/Договор — game_input_storage.hpp. */
void cache_sample(Device &device)
{
    Cache *cache = device.cache;
    if (!cache || !cache->active || !device.requested || !device.readable)
    {
        return;
    }
    double *row = cache->values + cache->next * cache->width;
    for (unsigned int i = 0; i < cache->width; ++i)
    {
        row[i] = device.controls[cache->indices[i]].value;
    }
    cache->next = (cache->next + 1U) % cache->capacity;
    if (cache->count < cache->capacity)
    {
        ++cache->count;
    }
}
}

namespace
{
using namespace fvm_game_input;


/* EN: Borrow an effectively enabled connection for caching operations.
 * RU: Заимствовать эффективно включённое подключение для кэша. */
Device *enabled_device(FVM_Context *context, FVM_GameInputHandle handle)
{
    Device *device = find(context->game_input_registry, handle);
    return device && device->requested && device->readable ? device : 0;
}


/* EN: Enforce configured context limit on all retained sample data, excluding
 * the ring that will be replaced; the independent per-device cap is separate.
 * RU: Проверить лимит контекста для всех хранимых выборок без заменяемого
 * кольца; отдельный предел устройства проверяется независимо. */
bool budget(const FVM_Context *context, const Device &replaced, size_t bytes)
{
    const unsigned long limit = context->runtime->config.memory_limit_bytes;
    if (!limit)
    {
        return true;
    }
    const FVM_GameInputRegistry &registry = *context->game_input_registry;
    for (unsigned int i = 0; i < registry.count; ++i)
    {
        const Device &other = registry.devices[i];
        if (&other != &replaced && other.cache)
        {
            bytes += other.cache->capacity * other.cache->width * sizeof(double);
        }
    }
    return bytes <= limit;
}
}

using namespace fvm_game_input;


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
FVM_Result fvm_game_input_cache_start(FVM_Context *context, FVM_GameInputHandle handle,
    unsigned int samples, unsigned int width, const unsigned int *indices)
{
    Device *device = enabled_device(context, handle);
    if (!device)
    {
        return FVM_UNSUPPORTED;
    }
    if (!samples || !width || width > FVM_GAME_INPUT_MAX_CONTROLS || !indices)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < width; ++i)
    {
        if (indices[i] >= device->info.control_count)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (samples > FVM_GAME_INPUT_MAX_CACHE_BYTES / sizeof(double) / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t count = static_cast<size_t>(samples) * width;
    if (!budget(context, *device, count * sizeof(double)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    Cache *candidate = new (std::nothrow) Cache(samples, width);
    if (!candidate)
    {
        return FVM_OUT_OF_MEMORY;
    }
    candidate->values = new (std::nothrow) double[count];
    if (!candidate->values)
    {
        delete candidate;
        return FVM_OUT_OF_MEMORY;
    }
    std::memcpy(candidate->indices, indices, width * sizeof(*indices));
    release_cache(*device);
    device->cache = candidate;
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
FVM_Result fvm_game_input_cache_stop(FVM_Context *context, FVM_GameInputHandle handle)
{
    Device *device = enabled_device(context, handle);
    if (!device)
    {
        return FVM_UNSUPPORTED;
    }
    if (device->cache)
    {
        device->cache->active = false;
        if (!device->cache->count)
        {
            release_cache(*device);
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
FVM_Result fvm_game_input_cache_view(FVM_Context *context, FVM_GameInputHandle handle, FVM_GameInputCacheView &out)
{
    const Device *device = enabled_device(context, handle);
    if (!device)
    {
        return FVM_UNSUPPORTED;
    }
    const Cache *cache = device->cache;
    if (cache)
    {
        out.values = cache->values;
        out.width = cache->width;
        out.capacity = cache->capacity;
        out.count = cache->count;
        out.oldest = (cache->next + cache->capacity - cache->count) % cache->capacity;
    }
    else
    {
        std::memset(&out, 0, sizeof(out));
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — game_input_registry.hpp. */
void fvm_game_input_cache_clear(FVM_Context *context, FVM_GameInputHandle handle)
{
    Device *device = find(context->game_input_registry, handle);
    if (device && device->cache)
    {
        if (!device->cache->active)
        {
            release_cache(*device);
        }
        else
        {
            device->cache->count = 0;
            device->cache->next = 0;
        }
    }
}
