/* Copyright (c) 2026 bhgv
 * [GC:] EN: Restore class identities and authored Array fields in an isolated worker graph.
 * RU: Восстанавливать классы и авторские поля Array в изолированном графе потока.
 */
#include "worker_array_graph.hpp"
#include "instance.hpp"
#include "array_instance.hpp"
#include "loader.hpp"
#include "worker_classes.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerGraphCapture::describe(FVM_Object &object, FVM_Object *&fields, size_t &klass) const
{
    fields = array_instance_fields(&object);
    if (!fields)
    {
        return FVM_NOT_FOUND;
    }
    const Instance target = instance(movie, fvm_movieclip_storage::object(&object));
    if (target.storage != fields || target.index >= movie.classes.size() ||
        fields->resource_kind != FVM_RESOURCE_PLAIN_OBJECT ||
        movie.classes[target.index].base != NativeArray)
    {
        return FVM_UNSUPPORTED;
    }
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
        if (index >= movie.classes.size() || movie.classes[index].base != NativeArray)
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
        const WorkerArrayBinding &binding = bindings[i];
        if (binding.array >= objects.size() || binding.fields >= objects.size() ||
            binding.klass >= movie.classes.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object &array = *objects[binding.array];
        FVM_Object &fields = *objects[binding.fields];
        const Class &klass = movie.classes[binding.klass];
        if (array.owner != movie.owner || array.resource_kind != FVM_RESOURCE_ARRAY ||
            array.resource || array.release_resource || fields.owner != movie.owner ||
            fields.resource_kind != FVM_RESOURCE_PLAIN_OBJECT || fields.resource_result_valid ||
            klass.base != NativeArray || klass.scope.empty() ||
            class_index(movie, klass.scope.back()) != binding.klass)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fields.resource_result = klass.scope.back();
        fields.resource_result_valid = true;
        array.resource = &fields;
    }
    return FVM_OK;
}
}
