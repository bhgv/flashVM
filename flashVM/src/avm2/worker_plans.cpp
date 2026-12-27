/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rebuild private applications without sharing heap identities with the owner.
 * RU: Воссоздавать закрытые домены приложений без общих с владельцем идентификаторов кучи.
 */
#include "worker_plans.hpp"
#include "application_search.hpp"
#include "domain_resource.hpp"
#include "library_values.hpp"
#include "worker_groups.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/execution.h"
#include "flashvm/movieclip.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Save exact external definitions so replay rejects a changed resolution.
 * RU: Сохранять точные внешние определения, чтобы отклонить изменившееся разрешение. */
struct WorkerDependency
{
    size_t derived;       /* Declaring class index. */
    size_t plan;          /* Launch ordinal of the exact selected plan. */
    size_t index;         /* Class index in the selected plan. */
    bool interface_type;  /* Select an interface binding rather than the class base. */
    unsigned char direct; /* Directness of an interface binding. */
};


/* [GC:] EN: Attach one privately prepared plan to a detached native root and scope.
 * RU: Привязать один подготовленный план к отделённому нативному корню и области. */
FVM_Result bind_root(FVM_Object &scope, FVM_AVM2Movie &plan, FVM_Object *&domain)
{
    FVM_Context *context = scope.owner;
    FVM_Object *root = 0;
    FVM_Result result = fvm_movieclip_create(context, "", 1, &root);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, root);
    FVM_Object *data = 0, *library = 0;
    result = state(root, data);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &library);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    library->properties["root"] = object(root);
    library->properties["prototype"] = object(root->prototype);
    data->properties["library"] = object(library);
    result = fvm_avm2_make_domain(context, plan, &domain);
    if (result == FVM_OK)
    {
        fvm_avm2_bind_domain(data, library, domain);
        result = bind_application_domain(*domain, scope);
    }
    return result;
}


}


/* EN: Own one plan's copied code and indices into the common value graph.
 * RU: Владеть копией кода одного плана и номерами в общем графе значений. */
struct WorkerPlans::Image
{
    fvm_detail::vector<unsigned char> bytes;       /* Copy of encoded ABC. */
    fvm_detail::vector<FVM_AVM2BlockImage> blocks;  /* Boundaries and frame registration. */
    fvm_detail::vector<WorkerDependency> dependencies; /* Verified plan edges for replay validation. */
    WorkerGlobals globals;                        /* Ready packages and their fixed slots. */
    WorkerClasses classes;                        /* Ready classes and their entered fields. */
    size_t visible;                               /* First unavailable script entry. */
    size_t group;                                 /* Private application domain ordinal. */
    size_t globals_offset;                        /* First global slot in the common packet. */
    unsigned int swf_version;                     /* Originating container version for private replay. */
    FVM_AVM2ApiProfile api_profile;                /* EN: Original selection. RU: Исходный профиль. */
    uint64_t transfer_id;                         /* Original declaration identity, independent of the heap. */


    /* EN: Rebuild verified code against the receiving facade and budget.
     * RU: Воссоздать проверенный код в пределах принимающего домена и бюджета. */
    FVM_Result prepare(FVM_AVM2Movie &plan, FVM_Object &scope, size_t limit) const
    {
        fvm_detail::vector<FVM_AVM2BlockSource> sources;
        const unsigned char *data = bytes.begin();
        for (size_t i = 0; i < blocks.size(); ++i)
        {
            const FVM_AVM2BlockImage &image = blocks[i];
            FVM_AVM2BlockSource source;
            source.data = data;
            source.size = image.size;
            source.frame = image.frame;
            source.lazy = image.lazy;
            const FVM_Result result = fvm_abc_read(data, image.size, source.layout);
            if (result != FVM_OK)
            {
                return result;
            }
            sources.push_back(source);
            data += image.size;
        }
        const fvm_detail::vector<FVM_AVM2SymbolSource> symbols;
        plan.swf_version = swf_version;
        plan.api_profile = api_profile;
        plan.enabled = true;
        return fvm_avm2_prepare(plan, sources, symbols, limit, &scope);
    }


    /* EN: Record exact base and interface resolutions chosen in the owner.
     * RU: Записать точные разрешения баз и интерфейсов, выбранные у владельца. */
    FVM_Result capture_dependencies(const FVM_AVM2Movie &movie, const WorkerPlanLookup &plans,
                                    FVM_ExecutionWorkScope &work)
    {
        for (size_t i = 0; i < movie.classes.size(); ++i)
        {
            const FVM_Result step = work.step();
            if (step != FVM_OK)
            {
                return step;
            }
            const Class &klass = movie.classes[i];
            if (klass.external_base.movie)
            {
                const WorkerDependency edge = {i, plans.index(klass.external_base.movie),
                    klass.external_base.index, false, 0};
                if (edge.plan == FVM_AVM2_NO_SLOT)
                {
                    return FVM_UNSUPPORTED;
                }
                dependencies.push_back(edge);
            }
            for (ExternalInterfaces::const_iterator j = klass.external_interfaces.begin();
                 j != klass.external_interfaces.end(); ++j)
            {
                const FVM_Result charged = work.step();
                if (charged != FVM_OK)
                {
                    return charged;
                }
                const ExternalBase &definition = j->first;
                const WorkerDependency edge = {i, plans.index(definition.movie), definition.index, true, j->second};
                if (edge.plan == FVM_AVM2_NO_SLOT)
                {
                    return FVM_UNSUPPORTED;
                }
                dependencies.push_back(edge);
            }
        }
        return FVM_OK;
    }


    /* EN: Check that the copied plan kept each external class identity.
     * RU: Проверить сохранение каждого внешнего класса в скопированном плане. */
    FVM_Result verify_dependencies(const FVM_AVM2Movie &movie, const FVM_Object &table) const
    {
        size_t count = 0;
        for (size_t i = 0; i < movie.classes.size(); ++i)
        {
            const Class &klass = movie.classes[i];
            count += klass.external_interfaces.size() + (klass.external_base.movie ? 1 : 0);
        }
        if (count != dependencies.size())
        {
            return FVM_UNSUPPORTED;
        }
        for (size_t i = 0; i < dependencies.size(); ++i)
        {
            const WorkerDependency &edge = dependencies[i];
            if (edge.derived >= movie.classes.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            const Class &klass = movie.classes[edge.derived];
            const ExternalBase expected = {fvm_avm2_domain_plan(load_object(&table, edge.plan)), edge.index};
            if (!expected.movie)
            {
                return FVM_UNSUPPORTED;
            }
            if (edge.interface_type)
            {
                const ExternalInterfaces::const_iterator actual = klass.external_interfaces.find(expected);
                if (actual == klass.external_interfaces.end() || actual->second != edge.direct)
                {
                    return FVM_UNSUPPORTED;
                }
            }
            else if (klass.external_base.movie != expected.movie || klass.external_base.index != expected.index)
            {
                return FVM_UNSUPPORTED;
            }
        }
        return FVM_OK;
    }
};


/* EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
WorkerPlans::WorkerPlans(size_t first) : first_(first), entry_(FVM_AVM2_NO_SLOT)
{
}


/* EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
WorkerPlans::~WorkerPlans()
{
    for (size_t i = 0; i < images_.size(); ++i)
    {
        delete images_[i];
    }
}


/* [GC:] EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
FVM_Result WorkerPlans::capture_code(const FVM_AVM2Movie &source, FVM_Object &table, WorkerSourceGroups &known,
                                     size_t &limit, FVM_ExecutionWorkScope &work, const WorkerPlanLookup *existing,
                                     unsigned int depth)
{
    if (depth == DomainLimit)
    {
        return FVM_UNSUPPORTED;
    }
    fvm_detail::vector<FVM_Value> groups;
    FVM_ValueVectorRootScope rooted(source.owner, groups);
    FVM_Result result = worker_scope_chain(source, groups, work);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t parent = FVM_AVM2_NO_SLOT;
    for (size_t remaining = groups.size(); remaining; --remaining)
    {
        FVM_Object *scope = groups[remaining - 1].object;
        const size_t identity = reinterpret_cast<size_t>(scope);
        const fvm_detail::map<size_t, size_t>::const_iterator prior = known.scopes.find(identity);
        if (prior != known.scopes.end())
        {
            parent = prior->second;
            continue;
        }
        if (limit < sizeof(size_t) || parents_.size() == FVM_EXEC_MAX_LITERAL_ENTRIES)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const size_t group = parents_.size();
        parents_.push_back(parent);
        known.scopes[identity] = group;
        parent = group;
        limit -= sizeof(size_t);
        FVM_Object *primary = load_object(scope, LibraryFirst);
        FVM_Object *additional = load_object(scope, AdditionalPlans);
        const size_t count = (primary ? 1 : 0) + (additional ? additional->indexed.size() : 0);
        for (size_t i = 0; i < count; ++i)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            FVM_Object *domain = i ? load_object(additional, i - 1) : primary;
            FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
            if (!plan || plan->owner != source.owner)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const size_t identity = reinterpret_cast<size_t>(plan);
            size_t ordinal = existing ? existing->index(plan) : FVM_AVM2_NO_SLOT;
            const fvm_detail::map<size_t, size_t>::const_iterator saved = known.plans.find(identity);
            if (saved != known.plans.end())
            {
                ordinal = saved->second;
            }
            if (ordinal == FVM_AVM2_NO_SLOT)
            {
                FVM_Value home;
                result = application_domain(*domain, home);
                if (result != FVM_OK)
                {
                    return result;
                }
                if (home.object != scope)
                {
                    result = capture_code(*plan, table, known, limit, work, existing, depth + 1);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    ordinal = known.plans[identity];
                }
            }
            if (ordinal != FVM_AVM2_NO_SLOT)
            {
                if (limit < sizeof(WorkerPlanReference))
                {
                    return FVM_OUT_OF_MEMORY;
                }
                limit -= sizeof(WorkerPlanReference);
                const WorkerPlanReference reference = {group, ordinal, images_.size()};
                references_.push_back(reference);
                known.plans[identity] = ordinal;
                continue;
            }
            const size_t code_size = fvm_avm2_domain_bytes(*plan);
            if (code_size > limit)
            {
                return FVM_OUT_OF_MEMORY;
            }
            limit -= code_size;
            ordinal = first_ + images_.size();
            known.plans[identity] = ordinal;
            table.indexed[ordinal] = object(domain);
            images_.push_back(0);
            images_.back() = new Image();
            Image &image = *images_.back();
            image.bytes = plan->abc_bytes;
            image.blocks = plan->abc_blocks;
            image.group = group;
            image.visible = plan->visible;
            image.swf_version = plan->swf_version;
            image.api_profile = plan->api_profile;
            image.transfer_id = plan->transfer_id;
        }
    }
    const fvm_detail::map<size_t, size_t>::const_iterator entry = known.plans.find(reinterpret_cast<size_t>(&source));
    if (entry == known.plans.end())
    {
        return FVM_UNSUPPORTED;
    }
    if (!depth && entry_ == FVM_AVM2_NO_SLOT)
    {
        entry_ = entry->second;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
FVM_Result WorkerPlans::capture_state(const WorkerPlanLookup &plans, fvm_detail::vector<FVM_Value> &values,
                                      WorkerSlots &slots, FVM_ExecutionWorkScope &work)
{
    for (size_t i = 0; i < images_.size(); ++i)
    {
        const FVM_AVM2Movie &movie = *plans.at(first_ + i);
        Image &image = *images_[i];
        FVM_Result result = image.capture_dependencies(movie, plans, work);
        if (result == FVM_OK)
        {
            image.globals_offset = values.size();
            result = image.globals.capture(movie, values, slots, work);
        }
        if (result == FVM_OK)
        {
            result = image.classes.capture(movie, values, slots, work);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
FVM_Result WorkerPlans::restore_code(FVM_Object &table, size_t &available, FVM_ExecutionWorkScope &work) const
{
    FVM_Context *context = table.owner;
    fvm_detail::vector<FVM_Value> groups;
    FVM_ValueVectorRootScope rooted(context, groups);
    if (table.indexed.size() != first_)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = restore_worker_groups(parents_, context, groups, available, work);
    if (result != FVM_OK || references_.size() > available / sizeof(WorkerPlanReference))
    {
        return result == FVM_OK ? FVM_OUT_OF_MEMORY : result;
    }
    available -= references_.size() * sizeof(WorkerPlanReference);
    size_t next = 0;
    for (size_t i = 0; i <= images_.size(); ++i)
    {
        while (next < references_.size() && references_[next].before == i)
        {
            const WorkerPlanReference &reference = references_[next++];
            FVM_Object *domain = load_object(&table, reference.plan);
            if (!domain)
            {
                return FVM_INVALID_ARGUMENT;
            }
            result = work.step();
            if (result == FVM_OK)
            {
                result = reference_application_plan(*domain, *groups[reference.group].object);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (i == images_.size())
        {
            break;
        }
        const Image &image = *images_[i];
        FVM_AVM2Movie plan;
        plan.transfer_id = image.transfer_id;
        result = work.step();
        if (result == FVM_OK)
        {
            result = image.prepare(plan, *groups[image.group].object, available);
        }
        if (result == FVM_OK)
        {
            result = image.verify_dependencies(plan, table);
        }
        const size_t code_size = result == FVM_OK ? fvm_avm2_domain_bytes(plan) : 0;
        if (result != FVM_OK || code_size > available)
        {
            return result == FVM_OK ? FVM_OUT_OF_MEMORY : result;
        }
        FVM_Object *domain = 0;
        result = bind_root(*groups[image.group].object, plan, domain);
        if (result != FVM_OK)
        {
            return result;
        }
        table.indexed[first_ + i] = object(domain);
        fvm_avm2_domain_plan(domain)->visible = image.visible;
        available -= code_size;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
FVM_Result WorkerPlans::allocate(const WorkerPlanLookup &plans, size_t &available) const
{
    for (size_t i = 0; i < images_.size(); ++i)
    {
        FVM_AVM2Movie &movie = *plans.at(first_ + i);
        const FVM_Result result = images_[i]->classes.allocate(movie, available);
        if (result != FVM_OK)
        {
            return result;
        }
        available -= movie.state_bytes;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
FVM_Result WorkerPlans::restore_state(const WorkerPlanLookup &plans, FVM_Object &packet, size_t &available,
                                      FVM_ExecutionWorkScope &work) const
{
    for (size_t i = 0; i < images_.size(); ++i)
    {
        FVM_AVM2Movie &movie = *plans.at(first_ + i);
        FVM_Object *root = 0;
        FVM_Result result = private_object(movie.library, "root", root);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t old_state = movie.state_bytes;
        const size_t limit = old_state + available;
        const Image &image = *images_[i];
        result = image.globals.restore(movie, root, &packet, image.globals_offset, limit, work);
        if (result == FVM_OK)
        {
            result = image.classes.restore(movie, root, &packet, limit, work, plans);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        available -= movie.state_bytes - old_state;
    }
    return FVM_OK;
}


/* EN/RU: See worker_plans.hpp. / См. worker_plans.hpp. */
FVM_AVM2Movie *WorkerPlans::entry(const WorkerPlanLookup &plans) const
{
    return plans.at(entry_);
}
}
