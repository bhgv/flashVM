/* Copyright (c) 2026 bhgv
 * [GC:] EN: Restore class identities and authored fields in an isolated worker graph.
 * RU: Восстанавливать классы и авторские поля в изолированном графе потока.
 */
#include "worker_array_graph.hpp"
#include "bound_method.hpp"
#include "external_classes.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "worker_classes.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphCapture::describe(FVM_Object &object, FVM_Object *&fields, size_t &klass) const
{
    const bool array = object.resource_kind == FVM_RESOURCE_ARRAY;
    const FVM_Value receiver = fvm_movieclip_storage::object(&object);
    if (instance_domain(movie.owner, receiver) != &movie)
    {
        return FVM_UNSUPPORTED;
    }
    const Instance target = instance(movie, receiver);
    if (!target.storage || target.index >= movie.classes.size() ||
        movie.classes[target.index].base != (array ? NativeArray : NativeObject) || foreign_ancestor(movie, target.index).movie)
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
    if (!describe_worker_class(movie, fvm_movieclip_storage::object(&object), scope))
    {
        return false;
    }
    if (classes)
    {
        (*classes)[index] = scope;
    }
    return true;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Object *WorkerGraphCapture::method_receiver(FVM_Object &function, size_t &method) const
{
    FVM_Object *receiver = 0;
    method = sample_bound_method(movie, function, receiver);
    if (method == FVM_AVM2_NO_METHOD)
    {
        return 0;
    }
    FVM_Object *fields = 0;
    size_t klass = 0;
    return movie.methods[method].static_member || describe(*receiver, fields, klass) == FVM_OK ? receiver : 0;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphRestore::prepare_classes(bool initialize_lazy) const
{
    FVM_ExecutionWorkScope work(movie.owner);
    for (WorkerClassBindings::const_iterator i = classes.begin(); i != classes.end(); ++i)
    {
        const WorkerScope &scope = i->second;
        if (scope.kind == ClassScope && (scope.index >= movie.classes.size() ||
            (!initialize_lazy && movie.classes[scope.index].scope.empty())))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value token;
        const FVM_Result result = read_worker_result_class(movie, scope, work, token);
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
        const size_t index = bindings[i].klass;
        const bool array = bindings[i].instance != bindings[i].fields;
        if (index >= movie.classes.size() || movie.classes[index].base != (array ? NativeArray : NativeObject))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const WorkerScope scope = {ClassScope, index, 0};
        FVM_Value token;
        const FVM_Result result = read_worker_result_class(movie, scope, work, token);
        if (result != FVM_OK)
        {
            return result;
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
    FVM_Value token;
    if (scope.kind == BuiltinScope)
    {
        const FVM_Result result = builtin_class(movie, static_cast<GlobalNative>(scope.index), token);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else if (scope.kind == ClassScope && scope.index < movie.classes.size() &&
        !movie.classes[scope.index].scope.empty())
    {
        token = movie.classes[scope.index].scope.back();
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
        if (binding.instance >= objects.size() || binding.fields >= objects.size() ||
            binding.klass >= movie.classes.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object &receiver = *objects[binding.instance];
        FVM_Object &fields = *objects[binding.fields];
        const Class &klass = movie.classes[binding.klass];
        const bool array = binding.instance != binding.fields;
        if (receiver.owner != movie.owner ||
            receiver.resource_kind != (array ? FVM_RESOURCE_ARRAY : FVM_RESOURCE_PLAIN_OBJECT) ||
            receiver.resource || receiver.release_resource || fields.owner != movie.owner ||
            fields.resource_kind != FVM_RESOURCE_PLAIN_OBJECT || fields.resource_result_valid ||
            klass.base != (array ? NativeArray : NativeObject) || klass.scope.empty() ||
            class_index(movie, klass.scope.back()) != binding.klass)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fields.resource_result = klass.scope.back();
        fields.resource_result_valid = true;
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
        if (binding.function >= objects.size() || binding.receiver >= objects.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = restore_bound_method(movie, *objects[binding.function], binding.method,
                                                       *objects[binding.receiver]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}
