/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain separate field tables through the managed instance storage.
 * RU: Удерживать отдельные таблицы полей через управляемое хранилище экземпляра.
 */
#include "instance_lineage.hpp"
#include "abc_ids.h"
#include "external_classes.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
const unsigned long BaseStorage = 0xffffffffUL; /* Above all counted field ordinals in a plan. */
}


/* [GC:] EN/RU: See instance_lineage.hpp. / См. instance_lineage.hpp. */
FVM_Object *inherited_instance_storage(const FVM_Object &storage)
{
    return load_object(&storage, BaseStorage);
}


/* [GC:] EN/RU: See instance_lineage.hpp. / См. instance_lineage.hpp. */
FVM_Result restore_instance_lineage(FVM_AVM2Movie &movie, size_t index, FVM_Object &storage)
{
    if (storage.owner != movie.owner || storage.resource_kind != FVM_RESOURCE_PLAIN_OBJECT ||
        storage.resource_result_valid || index >= movie.classes.size() ||
        movie.classes[index].scope.empty())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const ExternalBase base = foreign_ancestor(movie, index);
    FVM_Object *next = inherited_instance_storage(storage);
    if ((base.movie != 0) != (next != 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    storage.resource_result = movie.classes[index].scope.back();
    storage.resource_result_valid = true;
    return next ? restore_instance_lineage(*base.movie, base.index, *next) : FVM_OK;
}


/* EN/RU: See instance_lineage.hpp. / См. instance_lineage.hpp. */
FVM_Result initialize_instance_lineage(FVM_AVM2Movie &movie, size_t index, FVM_Object &storage,
                                      FVM_ExecutionWorkScope &work)
{
    const Class *lineage[FVM_AVM2_CLASS_DEPTH];
    FVM_Object *token = storage.resource_result.object;
    size_t count = 0;
    for (size_t current = index; current != FVM_AVM2_NO_CLASS; current = movie.classes[current].base_class)
    {
        if (!token)
        {
            return FVM_ERROR;
        }
        lineage[count++] = &movie.classes[current];
        token = class_base_token(movie, current, *token);
    }
    const ExternalBase &base = lineage[count - 1]->external_base;
    if (base.movie)
    {
        if (!token)
        {
            return FVM_ERROR;
        }
        FVM_Object *table = 0;
        FVM_Result result = fvm_object_create(movie.owner, &table);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope retained(movie.owner, table);
        table->resource_result = fvm_movieclip_storage::object(token);
        table->resource_result_valid = true;
        result = initialize_instance_lineage(*base.movie, base.index, *table, work);
        if (result != FVM_OK)
        {
            return result;
        }
        storage.indexed.set(BaseStorage, fvm_movieclip_storage::object(table));
    }
    while (count)
    {
        const FVM_Result result = initialize_fields(movie, &storage, lineage[--count]->instance, work);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN/RU: See instance_lineage.hpp. / См. instance_lineage.hpp. */
Instance project_instance(const FVM_AVM2Movie &movie, FVM_Object *storage)
{
    for (; storage && storage->resource_result_valid; storage = inherited_instance_storage(*storage))
    {
        const size_t index = class_index(movie, storage->resource_result);
        if (index != FVM_AVM2_NO_CLASS)
        {
            const Instance found = {storage, index};
            return found;
        }
    }
    const Instance missing = {0, FVM_AVM2_NO_CLASS};
    return missing;
}
}
