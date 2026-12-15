/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain small lifetime tokens across loaded domains without rooting parent movies.
 * RU: Удерживать токены срока жизни между доменами, не удерживая родительские фильмы.
 */
#include "loader_scope.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "domain_resource.hpp"
#include "initializer.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/async_tasks.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;

namespace
{
const unsigned long LoadScopeSlot = 0; /* Lifetime token in the domain resource. */

enum ScopeSlot
{
    ScopeLive,  /* Zero means the owning movie has been unloaded. */
    ScopeParent /* Parent token only, no parent domain edge. */
};


/* [GC:] EN: Find the lifetime token without allocating one.
 * RU: Найти токен срока жизни без выделения памяти. */
FVM_Object *find_scope(FVM_Object *domain)
{
    return load_object(domain, LoadScopeSlot);
}


/* [GC:] EN: Allocate one managed lifetime token on first use by a loader.
 * RU: Выделить управляемый токен срока жизни при первом использовании загрузчиком. */
FVM_Result ensure_scope(FVM_Object *domain, FVM_Object *parent_token, FVM_Object *&token)
{
    token = find_scope(domain);
    if (token)
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_object_create(domain->owner, &token);
    if (result == FVM_OK)
    {
        token->indexed[ScopeLive] = number(1);
        token->indexed[ScopeParent] = object(parent_token);
        domain->indexed[LoadScopeSlot] = object(token);
    }
    return result;
}
}


/* EN/RU: See loader_scope.hpp. / См. loader_scope.hpp. */
bool loader_scope_active(FVM_Object *domain)
{
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
    FVM_Object *root = 0, *data = 0;
    if (!movie || !movie->library || movie->unloaded || private_object(movie->library, "root", root) != FVM_OK ||
        state(root, data) != FVM_OK || fvm_avm2_timeline_domain(data) != domain)
    {
        return false;
    }
    unsigned int length = 0;
    for (FVM_Object *token = find_scope(domain); token; token = load_object(token, ScopeParent))
    {
        if (++length > FVM_AVM2_LOADER_NEST_LIMIT || !load_slot(token, ScopeLive).number)
        {
            return false;
        }
    }
    return true;
}


/* EN/RU: See loader_scope.hpp. / См. loader_scope.hpp. */
FVM_Result link_load_scope(FVM_Object *clip, FVM_Object *origin, FVM_Object *target)
{
    FVM_Object *data = 0;
    const FVM_Result valid = state(clip, data);
    if (valid != FVM_OK)
    {
        return valid;
    }
    FVM_Object *domain = fvm_avm2_bound_domain(data);
    if (!domain)
    {
        return FVM_OK;
    }
    FVM_Object *parent_token = 0, *child_token = 0;
    FVM_Result result = ensure_scope(origin, 0, parent_token);
    if (result == FVM_OK)
    {
        result = ensure_scope(domain, parent_token, child_token);
    }
    if (result == FVM_OK && !loader_scope_active(domain))
    {
        return FVM_UNSUPPORTED;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    return target ? bind_application_domain(*domain, *target) : parent_application_domain(*domain, *origin);
}


/* EN/RU: See loader_scope.hpp. / См. loader_scope.hpp. */
void retire_load_scope(FVM_Object *clip)
{
    FVM_Object *data = 0;
    if (state(clip, data) == FVM_OK)
    {
        FVM_Object *domain = fvm_avm2_bound_domain(data);
        FVM_AVM2Movie *movie = fvm_avm2_domain_plan(domain);
        if (movie)
        {
            movie->unloaded = true;
        }
        FVM_Object *token = domain ? find_scope(domain) : 0;
        if (token)
        {
            token->indexed[ScopeLive] = number(0);
        }
        if (movie)
        {
            fvm_async_cancel_retired_movies(clip->owner);
        }
    }
}
}
