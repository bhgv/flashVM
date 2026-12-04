/* Copyright (c) 2026 bhgv
 * EN: Present multiple native chooser results as independent AVM1 FileReference objects.
 * RU: Представить результаты множественного выбора отдельными объектами FileReference AVM1.
 */
#include "file_reference_state.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/table.h"
#include <new>

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Initialize a list receiver using the class's captured FileReference and Array.
 * RU: Создать список с захваченными классами FileReference и Array. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *data)
{
    if (fvm_connections::origin(context).version < FVM_SWF_VERSION_8)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *classes = static_cast<FVM_Object *>(data);
    FVM_Object *klass = 0, *array_class = 0, *list = 0;
    if (private_object(classes, "FileReferenceList", klass) != FVM_OK || !klass ||
        private_object(classes, "Array", array_class) != FVM_OK || !array_class)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_file::construct(context, klass, FVM_RESOURCE_FILE_REFERENCE_LIST, &list);
    FVM_Object *array = 0;
    if (result == FVM_OK)
    {
        result = fvm_function_construct(context, array_class, 0, 0, &array);
    }
    if (result == FVM_OK)
    {
        Properties &slots = list->resource_result.object->properties;
        slots["$classes"] = object(classes);
        slots["fileList"] = object(array);
        *out = object(list);
    }
    return result;
}


/* [GC:] EN: Return the current selected-file Array, initially empty.
 * RU: Вернуть массив выбранных файлов, изначально пустой. */
FVM_Result files(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (fvm_file::state(context, self, FVM_RESOURCE_FILE_REFERENCE_LIST))
    {
        return field(self->resource_result.object, "fileList", *out);
    }
    return FVM_OK;
}


/* [GC:] EN: Request a multi-file chooser and borrow any supplied filters through acceptance.
 * RU: Запросить диалог выбора нескольких файлов, заимствуя фильтры на время приёма. */
FVM_Result browse(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
    fvm_file::State *file = fvm_file::state(context, self, FVM_RESOURCE_FILE_REFERENCE_LIST);
    FVM_AVM1FileBinding &host = context->avm1_file;
    if (!file || !host.callback || host.dispatching || (file->generation == host.generation && file->serial))
    {
        return FVM_OK;
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context);
    if (origin.version < FVM_SWF_VERSION_8)
    {
        return FVM_OK;
    }
    FVM_AVM1FileRequest info = {FVM_AVM1_FILE_BROWSE_LIST, 0, 0, origin.source.c_str(), "", "", argc ? args : 0};
    return fvm_file::queue(context, self, *file, info, out);
}


/* [GC:] EN: Make independent files from entries without changing the prior public array.
 * RU: Создать отдельные файлы по entries, сохранив прежний открытый массив. */
FVM_Result build_files(FVM_Context *context, FVM_Object *list, const FVM_AVM1FileSelection *entries,
    unsigned int count, unsigned long generation, FVM_Object **out)
{
    FVM_Object *classes = list->resource_result.object->properties.find("$classes")->second.object;
    FVM_Object *array_class = 0, *file_class = 0, *array = 0;
    if (private_object(classes, "Array", array_class) != FVM_OK || !array_class ||
        private_object(classes, "FileReference", file_class) != FVM_OK || !file_class)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_function_construct(context, array_class, 0, 0, &array);
    for (unsigned int index = 0; result == FVM_OK && index < count; ++index)
    {
        FVM_Object *item = 0;
        result = fvm_file::construct_reference(context, file_class->constructable.root, &item);
        if (result != FVM_OK)
        {
            break;
        }
        fvm_file::State *state = fvm_file::state(context, item);
        if (!state)
        {
            return FVM_ERROR;
        }
        state->generation = generation;
        result = fvm_file::apply_selection(context, item, *state, entries[index]);
        if (result == FVM_OK)
        {
            const FVM_Value value = object(item);
            result = fvm_table_set_index(context, array, index, &value);
        }
    }
    if (result == FVM_OK)
    {
        *out = array;
    }
    return result;
}
}


/* [GC:] EN/RU: See avm1_file_reference.h. / См. avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_file_list_select(FVM_Context *context, FVM_Object *self,
    unsigned long serial, const FVM_AVM1FileSelection *entries, unsigned int count)
{
    fvm_file::State *file = context ? fvm_file::state(context, self, FVM_RESOURCE_FILE_REFERENCE_LIST) : 0;
    if (!file || !serial || (entries == 0) != (count == 0) ||
        context->destroying || context->gc_collecting || context->gc_releasing || context->avm1_file.dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long generation = context->avm1_file.generation;
    if (file->serial != serial || file->generation != generation)
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        if (!count)
        {
            file->serial = 0;
            return fvm_file::notify(context, self, "onCancel", 0);
        }
        FVM_Object *array = 0;
        const FVM_Result result = build_files(context, self, entries, count, generation, &array);
        if (result != FVM_OK)
        {
            return result;
        }
        if (file->serial != serial || context->avm1_file.generation != generation)
        {
            return FVM_NOT_FOUND;
        }
        self->resource_result.object->properties.find("fileList")->second = object(array);
        file->serial = 0;
        return fvm_file::notify(context, self, "onSelect", 0);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


const fvm_connections::Binding fvm_file_list_bindings[] = { /* Constructor, browse, getter and terminator. */
    {5421, "FileReferenceList", construct},
    {5422, "browse", browse},
    {5423, "fileList", files},
    {0, 0, 0}
};


/* [GC:] EN/RU: See host_services.hpp. / См. host_services.hpp. */
FVM_Result fvm_file_reference_list_stage(FVM_Context *context, FVM_Object *space, FVM_Object *file_class,
    fvm_movieclip_storage::Properties &globals)
{
    const size_t method_count = 2; /* Constructor and browse precede the getter. */
    Properties staged;
    staged["Object"] = globals["Object"];
    staged["Function"] = globals["Function"];
    FVM_Object *klass = 0, *classes = 0;
    FVM_Result result = fvm_connections::stage(context, staged, "FileReferenceList", fvm_file_list_bindings,
        method_count, false, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &classes);
    }
    if (result == FVM_OK)
    {
        const unsigned int flags = FVM_PROPERTY_BUILTIN_FLAGS | FVM_HOST_SERVICES_VERSION;
        classes->properties["Array"] = globals["Array"];
        classes->properties["FileReference"] = object(file_class);
        classes->properties["FileReferenceList"] = object(klass);
        klass->constructable.root = classes;
        klass->constructable.userdata = classes;
        klass->invocable = klass->constructable;
        FVM_Object *prototype = klass->properties.find("prototype")->second.object;
        prototype->accessors["fileList"].getter = files;
        prototype->attributes["fileList"] = flags | FVM_PROPERTY_READ_ONLY;
        space->properties["FileReferenceList"] = object(klass);
        space->attributes["FileReferenceList"] = flags;
    }
    return result;
}
