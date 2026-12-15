/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rebind detached Array fields to class identity in an isolated worker.
 * RU: Привязывать отделённые поля Array к классу в изолированном потоке.
 */
#include "worker_array_graph.hpp"
#include "instance.hpp"
#include "array_instance.hpp"
#include "initializer.hpp"
#include "loader_scope.hpp"
#include "script.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/swf.h"

namespace fvm_avm2
{


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerArrayCapture::describe(FVM_Object &object, FVM_Object *&fields, size_t &klass) const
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
FVM_Result WorkerArrayRestore::prepare_result_classes() const
{
    using namespace fvm_movieclip_storage;
    FVM_Context *context = movie.owner;
    FVM_ExecutionWorkScope work(context);
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    for (size_t i = 0; i < bindings.size(); ++i)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        const size_t index = bindings[i].klass;
        if (index >= movie.classes.size() || movie.classes[index].base != NativeArray)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Class &klass = movie.classes[index];
        if (!klass.scope.empty())
        {
            continue;
        }
        if (klass.entry >= movie.visible || !loader_scope_active(movie.resource) ||
            context->exception_pending || context->fault_pending)
        {
            return FVM_NOT_FOUND;
        }
        FVM_Object *root = 0;
        const FVM_Result result = private_object(movie.library, "root", root);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope retained(context, root);
        Script owner(context, movie, klass.entry, root, work);
        const bool running = context->avm2_running;
        context->avm2_running = true;
        FVM_Result initialized;
        try
        {
            initialized = owner.initialize(limit, 0);
        }
        catch (const std::bad_alloc &)
        {
            initialized = FVM_OUT_OF_MEMORY;
        }
        context->avm2_running = running;
        if (initialized != FVM_OK || klass.scope.empty())
        {
            return initialized == FVM_OK ? FVM_NOT_FOUND : initialized;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See worker_array_graph.hpp. / См. worker_array_graph.hpp. */
FVM_Result WorkerArrayRestore::apply(const fvm_detail::vector<FVM_Object *> &objects) const
{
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
