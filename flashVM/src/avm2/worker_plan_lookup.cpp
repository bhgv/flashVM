/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve copied plan indices against the receiving heap's rooted domains.
 * RU: Разрешать скопированные номера планов в удерживаемых доменах принимающей кучи.
 */
#include "worker_plan_lookup.hpp"
#include "domain_resource.hpp"
#include "initializer.hpp"
#include "loader_state.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See worker_plan_lookup.hpp. / См. worker_plan_lookup.hpp. */
FVM_Result WorkerPlanLookup::read(const FVM_Object &table)
{
    plans_.reserve(table.indexed.size());
    for (size_t i = 0; i < table.indexed.size(); ++i)
    {
        FVM_AVM2Movie *plan = fvm_avm2_domain_plan(load_object(&table, i));
        if (!plan || plan->owner != table.owner || !append(*plan))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return FVM_OK;
}


/* EN/RU: See worker_plan_lookup.hpp. / См. worker_plan_lookup.hpp. */
bool WorkerPlanLookup::append(FVM_AVM2Movie &plan)
{
    if (index(&plan) != FVM_AVM2_NO_SLOT)
    {
        return false;
    }
    const size_t ordinal = plans_.size();
    plans_.push_back(&plan);
    indices_[reinterpret_cast<size_t>(&plan)] = ordinal;
    return true;
}


/* EN/RU: See worker_plan_lookup.hpp. / См. worker_plan_lookup.hpp. */
size_t WorkerPlanLookup::index(const FVM_AVM2Movie *plan) const
{
    const fvm_detail::map<size_t, size_t>::const_iterator match = indices_.find(reinterpret_cast<size_t>(plan));
    return match == indices_.end() ? FVM_AVM2_NO_SLOT : match->second;
}


/* EN/RU: See worker_plan_lookup.hpp. / См. worker_plan_lookup.hpp. */
FVM_AVM2Movie *WorkerPlanLookup::at(size_t ordinal) const
{
    return ordinal < plans_.size() ? plans_[ordinal] : 0;
}
}
