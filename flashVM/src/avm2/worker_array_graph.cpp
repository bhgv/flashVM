/* Copyright (c) 2026 bhgv
 * [GC:] EN: Restore class identities and authored fields in an isolated worker graph.
 * RU: Восстанавливать классы и авторские поля в изолированном графе потока.
 */
#include "worker_array_graph.hpp"
#include "abc_ids.h"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "external_classes.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "instance_lineage.hpp"
#include "loader.hpp"
#include "worker_classes.hpp"
#include "../capi/variable_refs.hpp"
#include "../capi/local_cells.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Find an exact copied plan, allowing ordinal zero in the single-plan form.
 * RU: Найти точный скопированный план, допуская номер ноль для одного плана. */
FVM_AVM2Movie *receiving_plan(FVM_AVM2Movie &movie, const WorkerPlanLookup *plans, size_t ordinal)
{
    return plans ? plans->at(ordinal) : (ordinal == 0 ? &movie : 0);
}


}


/* EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphCapture::validate_ref(const FVM_Object &ref) const
{
    FVM_Object *domain = fvm_variable_ref_domain(&ref);
    if (!domain)
    {
        return FVM_OK;
    }
    if (plan_index(fvm_avm2_domain_plan(domain)) == FVM_AVM2_NO_SLOT)
    {
        return raise_error(movie.owner, NativeTypeError, "Class-typed Ref needs the original ABC plans",
            FVM_AVM2_COERCION_ERROR);
    }
    if (discovered)
    {
        const FVM_Result published = fvm_local_ref_discover_published(ref, *this);
        if (published != FVM_NOT_FOUND)
        {
            return published;
        }
        FVM_Value current;
        FVM_Result result = fvm_variable_ref_get(movie.owner, const_cast<FVM_Object *>(&ref), &current);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope keep(movie.owner, current.type == FVM_VALUE_OBJECT ? current.object : 0);
        FVM_ExecutionWorkScope work(movie.owner);
        result = fvm_local_worker_probe(movie.owner, current, work, *this, true);
        return result == FVM_UNSUPPORTED ? raise_error(movie.owner, NativeTypeError,
            "Class-typed Ref needs a portable value", FVM_AVM2_COERCION_ERROR) : result;
    }
    return FVM_OK;
}


/* EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
size_t WorkerGraphCapture::plan_index(const FVM_AVM2Movie *origin) const
{
    if (discovered && origin && origin != &movie && origin->owner == movie.owner)
    {
        (*discovered)[reinterpret_cast<size_t>(origin)] = origin;
        return 0;
    }
    return plans ? plans->index(origin) : (origin == &movie ? 0 : FVM_AVM2_NO_SLOT);
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphCapture::describe(FVM_Object &object, FVM_Object *&fields, size_t &klass, size_t &plan) const
{
    const bool array = object.resource_kind == FVM_RESOURCE_ARRAY;
    const FVM_Value receiver = fvm_movieclip_storage::object(&object);
    FVM_AVM2Movie *origin = instance_domain(movie.owner, receiver);
    plan = plan_index(origin);
    if (!origin || plan == FVM_AVM2_NO_SLOT)
    {
        return FVM_UNSUPPORTED;
    }
    const Instance target = instance(*origin, receiver);
    if (!target.storage || target.index >= origin->classes.size() ||
        origin->classes[target.index].base != (array ? NativeArray : NativeObject) ||
        target.storage->resource_result.object != origin->classes[target.index].scope.back().object)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *storage = inherited_instance_storage(*target.storage);
    for (ExternalBase base = foreign_ancestor(*origin, target.index); base.movie;
         base = foreign_ancestor(*base.movie, base.index))
    {
        if (plan_index(base.movie) == FVM_AVM2_NO_SLOT || !storage ||
            storage->owner != movie.owner || storage->resource_kind != FVM_RESOURCE_PLAIN_OBJECT ||
            !storage->resource_result_valid || class_index(*base.movie, storage->resource_result) != base.index ||
            storage->resource_result.object != base.movie->classes[base.index].scope.back().object)
        {
            return FVM_UNSUPPORTED;
        }
        storage = inherited_instance_storage(*storage);
    }
    if (storage)
    {
        return FVM_UNSUPPORTED;
    }
    if (array ? (target.storage->resource_kind != FVM_RESOURCE_PLAIN_OBJECT) :
        (target.storage != &object || object.resource_kind != FVM_RESOURCE_AVM2_INSTANCE))
    {
        return FVM_UNSUPPORTED;
    }
    fields = target.storage;
    klass = target.index;
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
bool WorkerGraphCapture::capture_class(FVM_Object &object, size_t index) const
{
    WorkerScope scope;
    const FVM_Value value = fvm_movieclip_storage::object(&object);
    const FVM_AVM2Movie *origin = fvm_avm2_class_domain(movie.owner, value);
    if (!origin)
    {
        origin = &movie;
    }
    const size_t plan = plan_index(origin);
    if (plan == FVM_AVM2_NO_SLOT || !describe_worker_class(*origin, value, scope))
    {
        return false;
    }
    if (classes)
    {
        scope.plan = plan;
        (*classes)[index] = scope;
    }
    return true;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Object *WorkerGraphCapture::method_receiver(FVM_Object &function, size_t &method, size_t &plan) const
{
    FVM_AVM2Movie *origin = fvm_avm2_domain_plan(function_domain(&function));
    plan = plan_index(origin);
    if (!origin || plan == FVM_AVM2_NO_SLOT)
    {
        return 0;
    }
    FVM_Object *receiver = 0;
    method = sample_bound_method(*origin, function, receiver);
    if (method == FVM_AVM2_NO_METHOD)
    {
        return 0;
    }
    FVM_Object *fields = 0;
    size_t klass = 0, receiver_plan = 0;
    if (origin->methods[method].static_member)
    {
        WorkerScope scope;
        return describe_worker_class(*origin, fvm_movieclip_storage::object(receiver), scope) ? receiver : 0;
    }
    return describe(*receiver, fields, klass, receiver_plan) == FVM_OK ? receiver : 0;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphRestore::prepare_classes(bool initialize_lazy) const
{
    FVM_ExecutionWorkScope work(movie.owner);
    for (WorkerClassBindings::const_iterator i = classes.begin(); i != classes.end(); ++i)
    {
        const WorkerScope &scope = i->second;
        FVM_AVM2Movie *plan = receiving_plan(movie, plans, scope.plan);
        if (!plan || (scope.kind == ClassScope && (scope.index >= plan->classes.size() ||
            (!initialize_lazy && plan->classes[scope.index].scope.empty()))))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value token;
        const FVM_Result result = read_worker_result_class(*plan, scope, work, token);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (!initialize_lazy)
    {
        return FVM_OK;
    }
    for (size_t i = 0; i < bindings.size(); ++i)
    {
        const WorkerInstanceBinding &binding = bindings[i];
        FVM_AVM2Movie *plan = receiving_plan(movie, plans, binding.plan);
        const bool array = binding.instance != binding.fields;
        if (!plan || binding.klass >= plan->classes.size() ||
            plan->classes[binding.klass].base != (array ? NativeArray : NativeObject))
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (ExternalBase current = {plan, binding.klass}; current.movie;
             current = foreign_ancestor(*current.movie, current.index))
        {
            const WorkerScope scope = {ClassScope, current.index, 0, 0};
            FVM_Value token;
            const FVM_Result result = read_worker_result_class(*current.movie, scope, work, token);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphRestore::read_class(size_t index, FVM_Object *&out) const
{
    const WorkerClassBindings::const_iterator i = classes.find(index);
    if (i == classes.end())
    {
        return FVM_NOT_FOUND;
    }
    const WorkerScope &scope = i->second;
    FVM_AVM2Movie *plan = receiving_plan(movie, plans, scope.plan);
    if (!plan)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value token;
    if (scope.kind == BuiltinScope)
    {
        const FVM_Result result = builtin_class(*plan, static_cast<GlobalNative>(scope.index), token);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (scope.kind == ClassScope && scope.index < plan->classes.size() &&
        !plan->classes[scope.index].scope.empty())
    {
        token = plan->classes[scope.index].scope.back();
    }
    else
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (token.type != FVM_VALUE_OBJECT || !token.object)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = token.object;
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphRestore::apply(const fvm_detail::vector<FVM_Object *> &objects) const
{
    for (WorkerClassBindings::const_iterator i = classes.begin(); i != classes.end(); ++i)
    {
        if (i->first >= objects.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (size_t i = 0; i < bindings.size(); ++i)
    {
        const WorkerInstanceBinding &binding = bindings[i];
        FVM_AVM2Movie *plan = receiving_plan(movie, plans, binding.plan);
        if (binding.instance >= objects.size() || binding.fields >= objects.size() ||
            !plan || binding.klass >= plan->classes.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object &receiver = *objects[binding.instance];
        FVM_Object &fields = *objects[binding.fields];
        const Class &klass = plan->classes[binding.klass];
        const bool array = binding.instance != binding.fields;
        if (receiver.owner != movie.owner ||
            receiver.resource_kind != (array ? FVM_RESOURCE_ARRAY : FVM_RESOURCE_PLAIN_OBJECT) ||
            receiver.resource || receiver.release_resource || fields.owner != movie.owner ||
            fields.resource_kind != FVM_RESOURCE_PLAIN_OBJECT || fields.resource_result_valid ||
            klass.base != (array ? NativeArray : NativeObject) || klass.scope.empty() ||
            class_index(*plan, klass.scope.back()) != binding.klass)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result linked = restore_instance_lineage(*plan, binding.klass, fields);
        if (linked != FVM_OK)
        {
            return linked;
        }
        if (array)
        {
            receiver.resource = &fields;
        }
        else
        {
            receiver.resource_kind = FVM_RESOURCE_AVM2_INSTANCE;
        }
    }
    for (size_t i = 0; i < methods.size(); ++i)
    {
        const WorkerMethodBinding &binding = methods[i];
        FVM_AVM2Movie *plan = receiving_plan(movie, plans, binding.plan);
        if (!plan || binding.function >= objects.size() || binding.receiver >= objects.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = restore_bound_method(*plan, *objects[binding.function], binding.method,
                                                       *objects[binding.receiver]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}
