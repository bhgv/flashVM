/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rehome a result and its newly loaded definitions without reinitializing the owner's classes.
 * RU: Переносить результат и новые определения без повторной инициализации классов владельца.
 */
#include "worker_return.hpp"
#include "loader.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/worker_context.h"
#include "../standard/movieclip_storage.hpp"
#include "../../ports/thread_port.h"
#include "flashvm/table.h"

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Copy the exact existing plan identities into a rooted scratch table.
 * RU: Скопировать точные исходные идентичности в удерживаемую временную таблицу. */
void seed_table(FVM_Object &table, const WorkerPlanLookup &launch)
{
    for (size_t i = 0; i < launch.size(); ++i)
    {
        table.indexed[i] = fvm_movieclip_storage::object(launch.at(i)->resource);
    }
}


/* EN: Read the receiving VM's normal script memory limit.
 * RU: Прочитать обычный предел памяти скрипта принимающей VM. */
size_t transfer_limit(const FVM_Context &context)
{
    const unsigned long configured = context.runtime->config.memory_limit_bytes;
    return configured ? configured : FVM_SWF_DEFAULT_LIMIT;
}
}


/* [GC:] EN/RU: See worker_return.hpp. / См. worker_return.hpp. */
FVM_Result finish_worker_loads(FVM_Context *context, FVM_ExecutionWorkScope &work)
{
    FVM_Result result = FVM_OK;
    while (result == FVM_OK && !context->avm2_loads.empty())
    {
        int stopped = 0;
        if (context->worker && fvm_worker_stop_requested(context->worker, &stopped) == FVM_OK && stopped)
        {
            return FVM_ERROR;
        }
        result = work.step();
        if (result == FVM_OK)
        {
            result = pump_loader(context, work);
        }
        if (result == FVM_OK && !context->avm2_loads.empty())
        {
            fvm_port_thread_sleep_us(1000);
        }
    }
    return result;
}


/* [GC:] EN/RU: See worker_return.hpp. / См. worker_return.hpp. */
FVM_Result WorkerReturnedPlans::capture(const FVM_AVM2Movie &source, const FVM_Value &value,
                                        const WorkerPlanLookup &launch, FVM_ExecutionWorkScope &work,
                                        bool use_session)
{
    fvm_detail::vector<FVM_Value> values(1);
    values[0] = value;
    FVM_ValueVectorRootScope roots(source.owner, values);
    WorkerDiscoveredPlans discovered;
    FVM_Result result = discover_worker_plans(source, values, work, discovered);
    if (result != FVM_OK)
    {
        return result == FVM_UNSUPPORTED ? FVM_NOT_FOUND : result;
    }
    WorkerDiscoveredPlans::const_iterator begin = discovered.begin();
    while (begin != discovered.end() && launch.index(begin->second) != FVM_AVM2_NO_SLOT)
    {
        ++begin;
    }
    if (begin == discovered.end())
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *table = 0;
    result = fvm_object_create(source.owner, &table);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(source.owner, table);
    seed_table(*table, launch);
    WorkerSourceGroups groups;
    size_t limit = transfer_limit(*source.owner);
    for (WorkerDiscoveredPlans::const_iterator i = begin; result == FVM_OK && i != discovered.end(); ++i)
    {
        if (launch.index(i->second) == FVM_AVM2_NO_SLOT)
        {
            result = added_.capture_code(*i->second, *table, groups, limit, work, &launch);
        }
    }
    WorkerPlanLookup plans;
    if (result == FVM_OK)
    {
        result = plans.read(*table);
    }
    if (result == FVM_OK)
    {
        WorkerSlots slots(source, work, &plans);
        result = added_.capture_state(plans, values, slots, work);
    }
    return result == FVM_OK ? packet_.write(source, values, work, plans, use_session) : result;
}


/* [GC:] EN/RU: See worker_return.hpp. / См. worker_return.hpp. */
FVM_Result WorkerReturnedPlans::restore(FVM_AVM2Movie &target, const WorkerPlanLookup &launch, FVM_Value &out) const
{
    FVM_Context *context = target.owner;
    FVM_Object *table = 0;
    FVM_Result result = fvm_object_create(context, &table);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, table);
    seed_table(*table, launch);
    FVM_ExecutionWorkScope work(context);
    size_t available = transfer_limit(*context);
    result = added_.restore_code(*table, available, work);
    WorkerPlanLookup plans;
    if (result == FVM_OK)
    {
        result = plans.read(*table);
    }
    if (result == FVM_OK)
    {
        result = added_.allocate(plans, available);
    }
    FVM_Value packet;
    if (result == FVM_OK)
    {
        result = packet_.read(target, packet, plans, true);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope packet_root(context, packet.object);
    result = added_.restore_state(plans, *packet.object, available, work);
    if (result == FVM_OK)
    {
        result = fvm_table_get_index(context, packet.object, 0, &out);
    }
    if (result == FVM_OK)
    {
        fvm_worker_note_avm2_import(context->worker);
    }
    return result;
}
}
