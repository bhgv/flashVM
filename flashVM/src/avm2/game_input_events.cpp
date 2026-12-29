/* Copyright (c) 2026 bhgv
 * [GC:] EN: Reconcile gamepad connections at an owner safe point, retaining
 * retired descriptors only through the individual listener sources.
 * RU: Согласовывать подключения в безопасной точке владельца; старые
 * описания удерживаются только через отдельные источники событий.
 */
#include "game_input_events.hpp"
#include "game_input_objects.hpp"
#include "loader_state.hpp"
#include "service_events.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/game_input_registry.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../gc/common/weak_object.hpp"
#include "../standard/movieclip_storage.hpp"
#include <new>

/* [GC:] EN: An intrusive, weak observation owned by one GameInput instance.
 * The object resource release unlinks it; no context-owned strong source root.
 * RU: Встроенное слабое наблюдение, которым владеет экземпляр GameInput.
 * Освобождение ресурса снимает запись; контекст не удерживает источник. */
class FVM_Context::GameInputObserver
{
    GameInputObserver **link_; /* Pointer to incoming list edge / Входящая ссылка. */
    GameInputObserver *next_;  /* Next older observer / Следующий наблюдатель. */
    FVM_WeakObjectRef source_; /* [GC:] Cleared on collection / Слабый источник. */

    GameInputObserver(const GameInputObserver &);
    GameInputObserver &operator=(const GameInputObserver &);

  public:


    /* [GC:] EN: Observe source and insert at head without allocation after construction.
     * RU: Наблюдать source и вставить в head без новых выделений. */
    explicit GameInputObserver(FVM_Object &source)
        : link_(&source.owner->game_input_observers), next_(*link_), source_(source)
    {
        if (next_)
        {
            next_->link_ = &next_;
        }
        *link_ = this;
    }


    /* EN: Unlink before freeing storage, including owner teardown.
     * RU: Снять запись перед освобождением, включая удаление владельца. */
    ~GameInputObserver()
    {
        *link_ = next_;
        if (next_)
        {
            next_->link_ = link_;
        }
    }


    /* [GC:] EN: Borrow the live source and next observer without entering script.
     * RU: Заимствовать живой источник и следующую запись без входа в скрипт. */
    GameInputObserver *read(FVM_Object *&source) const
    {
        source = source_.get();
        return next_;
    }
};

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
typedef FVM_Context::GameInputObserver GameInputObserver; /* Native context-local list record / Запись списка. */

namespace
{
const unsigned int GameSourceSeen = LibraryFirst; /* [GC:] Managed map of reported devices / Карта сообщённых устройств. */
const unsigned int GameSourceUnusable = LibrarySecond; /* [GC:] Reported unusable tokens / Сообщённые недоступные маркеры. */
const char *const DeviceUnusable = "deviceUnusable"; /* Public event type / Тип события. */
const char *const DeviceAdded = "deviceAdded"; /* Public event type / Тип события. */
const char *const DeviceRemoved = "deviceRemoved"; /* Public event type / Тип события. */


/* EN: Destroy the observer when its owning managed instance releases resources.
 * RU: Удалить наблюдателя при освобождении ресурсов управляемого экземпляра. */
void release_observer(void *data)
{
    delete static_cast<GameInputObserver *>(data);
}


/* EN: Check the three lifecycle event types without allocating or calling script.
 * RU: Проверить три подписки без выделения и выполнения скрипта. */
bool subscribed(FVM_Object &source)
{
    FVM_Object *table = 0;
    FVM_Value added, removed, unusable;
    fvm_value_string(&added, DeviceAdded);
    fvm_value_string(&removed, DeviceRemoved);
    fvm_value_string(&unusable, DeviceUnusable);
    return event_table(source, false, table) == FVM_OK &&
        (has_listener(table, added, true) || has_listener(table, removed, true) || has_listener(table, unusable, true));
}


/* [GC:] EN: Collect live subscribed sources in a caller-rooted vector. Drop
 * stale state for unsubscribed sources so removed devices need not remain live.
 * RU: Собрать живые подписанные источники в удерживаемый вектор; без
 * подписок сбросить состояние, не удерживать удалённые устройства. */
FVM_Result collect_sources(FVM_Context *context, fvm_detail::vector<FVM_Value> &sources,
                           FVM_ExecutionWorkScope &work)
{
    GameInputObserver *observer = context->game_input_observers;
    while (observer)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        FVM_Object *source = 0;
        observer = observer->read(source);
        if (!source)
        {
            continue;
        }
        if (subscribed(*source))
        {
            sources.push_back(object(source));
        }
        else
        {
            source->indexed.erase(GameSourceSeen);
            source->indexed.erase(GameSourceUnusable);
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Capture one ordered registry snapshot before listeners run.
 * Live descriptor identities remain rooted in out even if callbacks detach them.
 * RU: Снять упорядоченный снимок до обработчиков; out удерживает идентичности
 * даже при отключении устройства из обработчика. */
FVM_Result capture_devices(FVM_Context *context, fvm_detail::vector<FVM_Value> &out,
                           bool *unusable, FVM_ExecutionWorkScope &work)
{
    int available = 0;
    unsigned int count = 0;
    FVM_Result result = fvm_game_input_status(context, &available, &count);
    out.reserve(count);
    for (unsigned int i = 0; result == FVM_OK && i < count; ++i)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            break;
        }
        FVM_GameInputDeviceInfo info;
        info.struct_size = sizeof(info);
        result = fvm_game_input_device_at(context, i, &info);
        if (result == FVM_OK)
        {
            FVM_Value device;
            result = game_device_value(context, info, device);
            if (result == FVM_OK)
            {
                int readable = 0;
                result = fvm_game_input_get_usable(context, info.handle, &readable);
                if (result == FVM_OK)
                {
                    unusable[i] = readable == 0;
                    out.push_back(device);
                }
            }
        }
    }
    return result;
}


/* EN: Test whether a connection token belonged to the captured live snapshot.
 * RU: Проверить наличие маркера подключения в снятом живом снимке. */
bool contains(const fvm_detail::vector<FVM_Value> &devices, FVM_GameInputHandle handle)
{
    for (size_t i = 0; i < devices.size(); ++i)
    {
        if (game_device_handle(*devices[i].object) == handle)
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN: Deliver removals in token order, erasing each record before the
 * listener. A temporary root retains its immutable descriptor after erasure.
 * RU: Доставить удаления по маркерам; удалить запись до обработчика.
 * Временный корень удерживает описание после удаления записи. */
FVM_Result removed_devices(FVM_Object &source, FVM_Object &seen, FVM_Object &reported_unusable,
                           const fvm_detail::vector<FVM_Value> &devices, FVM_ExecutionWorkScope &work)
{
    for (Slots::iterator i = seen.indexed.begin(); i != seen.indexed.end();)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        const unsigned long handle = i->first;
        const FVM_Value device = i->second;
        ++i;
        if (!contains(devices, handle))
        {
            FVM_ObjectRootScope retained(source.owner, device.object);
            seen.indexed.erase(handle);
            reported_unusable.indexed.erase(handle);
            const FVM_Result result = service_event(source, NativeGameInputEvent, DeviceRemoved, &device);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (source.owner->player9_system_paused)
        {
            break;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Record and deliver new connections in the snapshot enumeration
 * order; callbacks cannot invalidate the rooted snapshot or create duplicate events.
 * RU: Записать и доставить новые подключения в порядке снимка; callbacks
 * не могут инвалидировать удерживаемый снимок или продублировать события. */
FVM_Result added_devices(FVM_Object &source, FVM_Object &seen, FVM_Object &reported_unusable,
                         const fvm_detail::vector<FVM_Value> &devices, const bool *unusable, FVM_ExecutionWorkScope &work)
{
    for (size_t i = 0; i < devices.size() && !source.owner->player9_system_paused; ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        const FVM_Value device = devices[i];
        const FVM_GameInputHandle handle = game_device_handle(*device.object);
        if (seen.indexed.find(handle) == seen.indexed.end())
        {
            seen.indexed[handle] = device;
            const FVM_Result result = service_event(source, NativeGameInputEvent, DeviceAdded, &device);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        /* EN: A connected but unreadable device is not detached. Report its
         * unavailable edge independently, once, and clear the edge on recovery.
         * RU: Недоступное подключение не удаляется. Сообщить отдельно один
         * переход в недоступность; сбросить отметку при восстановлении. */
        if (!unusable[i])
        {
            reported_unusable.indexed.erase(handle);
        }
        else if (!source.owner->player9_system_paused &&
                 reported_unusable.indexed.find(handle) == reported_unusable.indexed.end())
        {
            fvm_value_boolean(&reported_unusable.indexed[handle], true);
            const FVM_Result result = service_event(source, NativeGameInputEvent, DeviceUnusable, &device);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Reconcile one source. Its private managed map owns prior identities;
 * creation and publication occur before the first listener allocation.
 * RU: Согласовать один источник; его закрытая карта владеет прежними
 * идентичностями. Карта публикуется до выделений обработчика. */
FVM_Result reconcile(FVM_Object &source, const fvm_detail::vector<FVM_Value> &devices,
                     const bool *unusable, FVM_ExecutionWorkScope &work)
{
    if (!subscribed(source))
    {
        source.indexed.erase(GameSourceSeen);
        source.indexed.erase(GameSourceUnusable);
        return FVM_OK;
    }
    FVM_Object *seen = load_object(&source, GameSourceSeen);
    if (!seen)
    {
        FVM_Result result = fvm_object_create(source.owner, &seen);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope retained(source.owner, seen);
        source.indexed[GameSourceSeen] = object(seen);
    }
    FVM_ObjectRootScope retained(source.owner, seen);
    FVM_Object *reported_unusable = load_object(&source, GameSourceUnusable);
    if (!reported_unusable)
    {
        const FVM_Result result = fvm_object_create(source.owner, &reported_unusable);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope retained_flags(source.owner, reported_unusable);
        source.indexed[GameSourceUnusable] = object(reported_unusable);
    }
    FVM_ObjectRootScope retained_flags(source.owner, reported_unusable);
    const FVM_Result result = removed_devices(source, *seen, *reported_unusable, devices, work);
    return result == FVM_OK ? added_devices(source, *seen, *reported_unusable, devices, unusable, work) : result;
}
}


/* [GC:] EN/RU: Contract/Договор — game_input_events.hpp. */
FVM_Result observe_game_input(FVM_Object &source)
{
    GameInputObserver *observer = new (std::nothrow) GameInputObserver(source);
    if (!observer)
    {
        return FVM_OUT_OF_MEMORY;
    }
    source.resource = observer;
    source.release_resource = release_observer;
    return FVM_OK;
}


/* [GC:] EN/RU: Contract/Договор — game_input_events.hpp. */
FVM_Result poll_game_input(FVM_Context *context, FVM_ExecutionWorkScope &work)
{
    if (!context->game_input_observers || context->player9_system_paused || context->avm2_running || context->avm2_loading)
    {
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> sources;
    FVM_ValueVectorRootScope source_roots(context, sources);
    FVM_Result result = collect_sources(context, sources, work);
    if (result != FVM_OK || sources.empty())
    {
        return result;
    }
    fvm_detail::vector<FVM_Value> devices;
    FVM_ValueVectorRootScope device_roots(context, devices);
    bool unusable[FVM_GAME_INPUT_MAX_DEVICES];
    result = capture_devices(context, devices, unusable, work);
    /* EN: Oldest source first, matching registration order.
     * RU: Сначала самый ранний источник, в порядке регистрации. */
    for (size_t i = sources.size(); result == FVM_OK && i && !context->player9_system_paused; --i)
    {
        result = reconcile(*sources[i - 1].object, devices, unusable, work);
    }
    return result;
}


/* [GC:] EN/RU: Contract/Договор — game_input_events.hpp. */
FVM_Result frame_game_input_changes(FVM_Context *context, FVM_ExecutionWorkScope &work)
{
    if (!context->game_input_devices || context->player9_system_paused ||
        context->avm2_running || context->avm2_loading)
    {
        return FVM_OK;
    }
    FVM_GameInputHandle handles[FVM_GAME_INPUT_MAX_DEVICES];
    const unsigned int count = fvm_game_input_frame_changes(context, handles);
    for (unsigned int i = 0; i < count && !context->player9_system_paused; ++i)
    {
        FVM_Object *device = load_object(context->game_input_devices, handles[i]);
        if (!device || !game_device_enabled(*device))
        {
            fvm_game_input_clear_changes(context, handles[i]);
            continue;
        }
        FVM_ObjectRootScope retained(context, device);
        const unsigned int controls = static_cast<unsigned int>(load_slot(device, GameDeviceCount).number);
        for (unsigned int j = 0; j < controls && !context->player9_system_paused &&
            game_device_enabled(*device); ++j)
        {
            FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (fvm_game_input_take_change(context, handles[i], j))
            {
                /* [GC:] The rooted device owns the control throughout the call.
                 * RU: Удерживаемое устройство владеет контролом во время вызова. */
                FVM_Object *control = load_object(device, GameDeviceControlFirst + j);
                result = service_event(*control, NativeEvent, "change");
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
    }
    return FVM_OK;
}
}
