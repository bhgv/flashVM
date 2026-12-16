/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve application definition search across worker heaps.
 * RU: Сохранять поиск определений приложений между кучами потока и владельца.
 */
#include "worker_groups.hpp"
#include "application_search.hpp"
#include "library_values.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See worker_groups.hpp. / См. worker_groups.hpp. */
FVM_Result worker_scope_chain(const FVM_AVM2Movie &source, fvm_detail::vector<FVM_Value> &scopes,
                              FVM_ExecutionWorkScope &work)
{
    FVM_Value scope;
    FVM_Result result = application_domain(*source.resource, scope);
    while (result == FVM_OK && scope.type == FVM_VALUE_OBJECT && scope.object)
    {
        if (scopes.size() == DomainLimit)
        {
            return FVM_UNSUPPORTED;
        }
        scopes.push_back(scope);
        result = work.step();
        if (result == FVM_OK)
        {
            result = read_parent_domain(*scope.object, scope);
        }
    }
    return result;
}


/* [GC:] EN/RU: See worker_groups.hpp. / См. worker_groups.hpp. */
FVM_Result restore_worker_groups(const fvm_detail::vector<size_t> &parents, FVM_Context *context,
                                 fvm_detail::vector<FVM_Value> &scopes, size_t &available,
                                 FVM_ExecutionWorkScope &work)
{
    if (parents.size() > available / sizeof(size_t))
    {
        return FVM_OUT_OF_MEMORY;
    }
    available -= parents.size() * sizeof(size_t);
    scopes.reserve(parents.size());
    for (size_t i = 0; i < parents.size(); ++i)
    {
        FVM_Value scope;
        FVM_Result result = work.step();
        if (result == FVM_OK)
        {
            result = new_library_value(context, NativeApplicationDomain, scope);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        scopes.push_back(scope);
        const size_t parent = parents[i];
        scope.object->indexed[LibrarySecond] = parent == FVM_AVM2_NO_SLOT ? object(0) : scopes[parent];
    }
    return FVM_OK;
}
}
