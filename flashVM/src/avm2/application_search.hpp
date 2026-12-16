/* Copyright (c) 2026 bhgv
 * [GC:] EN: Walk the registered plans of an application domain in resolution order.
 * RU: Обходить зарегистрированные планы домена приложения в порядке разрешения имён.
 */
#ifndef FVM_AVM2_APPLICATION_SEARCH_HPP
#define FVM_AVM2_APPLICATION_SEARCH_HPP /* Guard domain traversal shared by linking and runtime. */
#include "domain_resource.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
const unsigned long AdditionalPlans = LibraryFourth; /* Dense managed list of plans after the primary plan. */
const unsigned int DomainLimit = 64U; /* Work bound for following inherited definition scopes. */


/* [GC:] EN: Visit live plans in domain order until lookup returns a result other than NOT_FOUND.
 * Charge the caller for each additional plan and parent edge. Root the current facade.
 * RU: Обойти живые планы в порядке домена до результата lookup, отличного от NOT_FOUND.
 * Учесть дополнительные планы и родителей в бюджете. Удерживать текущий домен. */
template <typename Lookup>
FVM_Result visit_domains(FVM_Object &scope, FVM_ExecutionWorkScope &work, const Lookup &lookup)
{
    fvm_detail::vector<FVM_Value> search(1);
    FVM_ValueVectorRootScope roots(scope.owner, search);
    search[0] = fvm_movieclip_storage::object(&scope);
    for (unsigned int level = 0; search[0].object && level < DomainLimit; ++level)
    {
        FVM_Object *current = search[0].object;
        FVM_AVM2Movie *primary = fvm_avm2_domain_plan(load_object(current, LibraryFirst));
        FVM_Result result = lookup(primary);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
        FVM_Object *plans = load_object(current, AdditionalPlans);
        if (plans)
        {
            for (size_t i = 0; i < plans->indexed.size(); ++i)
            {
                result = work.step();
                if (result != FVM_OK)
                {
                    return result;
                }
                FVM_AVM2Movie *member = fvm_avm2_domain_plan(load_object(plans, i));
                result = lookup(member);
                if (result != FVM_NOT_FOUND)
                {
                    return result;
                }
            }
        }
        result = read_parent_domain(*current, search[0]);
        if (result == FVM_OK)
        {
            result = work.step();
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_NOT_FOUND;
}


}
#endif
