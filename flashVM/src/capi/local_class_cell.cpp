/* Copyright (c) 2026 bhgv
 * [GC:] EN: Encode and restore class-typed cell snapshots without retaining another heap.
 * RU: Записывать и восстанавливать снимки классовых ячеек без удержания чужой кучи.
 */
#include "local_class_cell.hpp"
#include "local_cells.hpp"
#include "graph_slot_reader.hpp"
#include "../avm2/abc_ids.h"
#include "../avm2/domain_resource.hpp"
#include "../avm2/host_bindings.hpp"
#include "../avm2/initializer.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/serialization.h"
#include <new>

namespace
{
using namespace fvm_avm2;
using fvm_movieclip_storage::object;


/* [GC:] EN: Gather the exact destination plans in snapshot order into rooted slots.
 * Charge the scan against work. Duplicated or absent identities have no unique binding.
 * RU: Собрать точные планы получателя в удерживаемые слоты по порядку снимка.
 * Учесть обход в work. При повторе или отсутствии идентификатора привязка невозможна. */
FVM_Result find_plans(FVM_Context *context, const fvm_detail::vector<uint64_t> &identities,
                      fvm_detail::vector<FVM_Value> &roots, FVM_ExecutionWorkScope &work, const FVM_Object *holder)
{
    typedef fvm_detail::map<uint64_t, size_t> PlanOrdinals;
    PlanOrdinals wanted;
    for (size_t i = 0; i < identities.size(); ++i)
    {
        wanted[identities[i]] = i;
        roots.push_back(object(0));
    }
    size_t found = 0;
    const size_t count = holder ? holder->indexed.size() : context->objects.size();
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        FVM_Object *domain = holder ? holder->indexed.find(i)->second.object : context->objects[i];
        const FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
        if (!plan)
        {
            continue;
        }
        const PlanOrdinals::const_iterator match = wanted.find(plan->transfer_id);
        if (match != wanted.end())
        {
            if (roots[match->second].object)
            {
                return fvm_class_cell_missing_plan(context);
            }
            roots[match->second] = object(domain);
            ++found;
        }
    }
    return found == identities.size() ? FVM_OK : fvm_class_cell_missing_plan(context);
}


/* [GC:] EN: Encode a checked rooted value and retain only private class metadata outside the bytes.
 * RU: Записать проверенное удерживаемое значение, сохранив рядом с байтами лишь метаданные классов. */
FVM_Result encode(FVM_AVM2Movie &declaring, const FVM_Value &value, FVM_ClassCellSnapshot &out)
{
    FVM_Context *context = declaring.owner;
    FVM_ExecutionWorkScope work(context);
    WorkerDiscoveredPlans discovered;
    const WorkerGraphCapture probe = {declaring, 0, 0, 0, 0, &discovered};
    FVM_Result result = fvm_local_worker_probe(context, value, work, probe, true);
    if (result != FVM_OK)
    {
        return result;
    }
    WorkerPlanLookup plans;
    plans.append(declaring);
    out.plans.push_back(declaring.transfer_id);
    fvm_detail::map<uint64_t, bool> used;
    used[declaring.transfer_id] = true;
    for (WorkerDiscoveredPlans::const_iterator i = discovered.begin(); i != discovered.end(); ++i)
    {
        FVM_AVM2Movie &plan = *fvm_avm2_domain_plan(i->second->resource);
        if (plans.append(plan))
        {
            if (used.find(plan.transfer_id) != used.end())
            {
                return fvm_class_cell_missing_plan(context);
            }
            used[plan.transfer_id] = true;
            out.plans.push_back(plan.transfer_id);
        }
    }
    const WorkerGraphCapture graph = {declaring, &out.instances, &out.classes, &out.methods, &plans, 0};
    return fvm_local_snapshot(context, &value, &out.data, &out.size, true, &graph);
}
}


/* EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_missing_plan(FVM_Context *context)
{
    return fvm_avm2::raise_error(context, fvm_avm2::NativeTypeError,
        "Class-typed Ref needs the original ABC plans", FVM_AVM2_COERCION_ERROR);
}


/* EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_ClassCellSnapshot::~FVM_ClassCellSnapshot()
{
    fvm_serialized_free(data);
}


/* [GC:] EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_type(const FVM_RefConstraint *constraint, FVM_ClassCellType &type)
{
    if (constraint)
    {
        const FVM_AVM2Movie *plan = fvm_avm2_domain_plan(constraint->domain);
        if (!plan || !plan->transfer_id || !constraint->check)
        {
            return FVM_INVALID_ARGUMENT;
        }
        type.plan = plan->transfer_id;
        type.check = constraint->check;
        type.ordinal = constraint->ordinal;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_constraint(FVM_Context *context, const FVM_ClassCellType &type, FVM_RefConstraint &out)
{
    if (!type.plan)
    {
        return FVM_NOT_FOUND;
    }
    FVM_NativeCallGuard guard(context);
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<uint64_t> ids;
    ids.push_back(type.plan);
    fvm_detail::vector<FVM_Value> roots;
    FVM_ValueVectorRootScope keep(context, roots);
    const FVM_Result result = find_plans(context, ids, roots, work, NULL);
    if (result == FVM_OK)
    {
        out.check = type.check;
        out.domain = roots[0].object;
        out.ordinal = type.ordinal;
    }
    return result;
}


/* [GC:] EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_enroll(FVM_Context *context, FVM_Object &holder, FVM_ClassCellPlanSet &accepted)
{
    FVM_NativeCallGuard guard(context);
    FVM_ExecutionWorkScope work(context);
    typedef fvm_detail::map<uint64_t, FVM_Object *> Domains;
    Domains domains;
    for (size_t i = 0; i < context->objects.size(); ++i)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        FVM_Object *domain = context->objects[i];
        const FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
        if (plan)
        {
            const Domains::iterator prior = domains.find(plan->transfer_id);
            if (prior == domains.end())
            {
                domains[plan->transfer_id] = domain;
            }
            else
            {
                prior->second = NULL;
            }
        }
    }
    for (Domains::const_iterator i = domains.begin(); i != domains.end(); ++i)
    {
        if (i->second)
        {
            accepted[i->first] = true;
            const size_t next = holder.indexed.size();
            holder.indexed[next] = object(i->second);
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_encode(FVM_Context *context, const FVM_ClassCellType &type,
                                 const FVM_Value &value, FVM_ClassCellSnapshot *&out)
{
    FVM_ClassCellSnapshot *copy = 0;
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_RefConstraint binding;
        FVM_Result result = fvm_class_cell_constraint(context, type, binding);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope keep(context, binding.domain);
        FVM_ObjectRootScope keep_value(context, value.type == FVM_VALUE_OBJECT ? value.object : 0);
        FVM_Value checked = value;
        result = binding.check(*binding.domain, binding.ordinal, checked);
        if (result == FVM_OK && checked.type == FVM_VALUE_NULL)
        {
            out = NULL;
            return FVM_OK;
        }
        if (result == FVM_OK)
        {
            copy = new FVM_ClassCellSnapshot;
            result = encode(*fvm_avm2_domain_plan(binding.domain), checked, *copy);
        }
        if (result != FVM_OK)
        {
            delete copy;
            return result == FVM_UNSUPPORTED ? raise_error(context, NativeTypeError,
                "Class-typed Ref needs a portable value", FVM_AVM2_COERCION_ERROR) : result;
        }
        out = copy;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        delete copy;
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_decode(FVM_Context *context, const FVM_ClassCellSnapshot &snapshot,
                                 const FVM_Object &holder, FVM_Value *out)
{
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_ExecutionWorkScope work(context);
        fvm_detail::vector<FVM_Value> roots;
        FVM_ValueVectorRootScope keep(context, roots);
        const FVM_Result result = find_plans(context, snapshot.plans, roots, work, &holder);
        if (result != FVM_OK)
        {
            return result;
        }
        WorkerPlanLookup plans;
        for (size_t i = 0; i < roots.size(); ++i)
        {
            plans.append(*fvm_avm2_domain_plan(roots[i].object));
        }
        const WorkerGraphRestore restore = {*plans.at(0), snapshot.instances, snapshot.classes, snapshot.methods, &plans};
        const FVM_Result prepared = restore.prepare_classes(false);
        return prepared == FVM_OK ? fvm_deserialize_graph_slots(context, snapshot.data, snapshot.size, out, &restore) : prepared;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}

/* [GC:] EN/RU: See local_class_cell.hpp. / См. local_class_cell.hpp. */
FVM_Result fvm_class_cell_discover(FVM_LocalCell &cell, const fvm_avm2::WorkerGraphCapture &graph)
{
    FVM_ClassCellPlanSet retained;
    const FVM_Result read = fvm_class_cell_published_ids(cell, retained);
    if (read != FVM_OK || retained.empty())
    {
        return read;
    }
    fvm_detail::vector<uint64_t> ids;
    for (FVM_ClassCellPlanSet::const_iterator i = retained.begin(); i != retained.end(); ++i)
    {
        ids.push_back(i->first);
    }
    FVM_Context *context = graph.movie.owner;
    FVM_NativeCallGuard guard(context);
    FVM_ExecutionWorkScope work(context);
    fvm_detail::vector<FVM_Value> roots;
    FVM_ValueVectorRootScope keep(context, roots);
    const FVM_Result found = find_plans(context, ids, roots, work, NULL);
    if (found != FVM_OK)
    {
        return found;
    }
    for (size_t i = 0; i < roots.size(); ++i)
    {
        if (graph.plan_index(fvm_avm2_domain_plan(roots[i].object)) == FVM_AVM2_NO_SLOT)
        {
            return fvm_class_cell_missing_plan(context);
        }
    }
    return FVM_OK;
}
