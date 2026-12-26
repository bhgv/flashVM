/* Copyright (c) 2026 bhgv
 * EN: AVM1 FileReference and the explicit chooser and transfer host lifecycle.
 * RU: FileReference AVM1 и жизненный цикл выбора и передачи через хост.
 */
#include "file_reference_state.hpp"
#include "../core/native_call_guard.hpp"
#include "flashvm/avm1_file_reference.h"
#include <cstring>
#include <new>

namespace fvm_file
{
using namespace fvm_movieclip_storage;


/* [GC:] EN/RU: See file_reference_state.hpp. / См. file_reference_state.hpp. */
FVM_Result construct_reference(FVM_Context *context, FVM_Object *capture, FVM_Object **out)
{
    FVM_Object *klass = 0, *instance = 0, *date = 0;
    if (private_object(capture, "$class", klass) != FVM_OK || !klass)
    {
        /* EN: Older graphs captured the constructor itself. / RU: Старые графы хранили сам конструктор. */
        klass = capture;
    }
    private_object(capture, "$date", date);
    FVM_Result result = fvm_file::construct(context, klass, FVM_RESOURCE_FILE_REFERENCE, &instance);
    if (result == FVM_OK)
    {
        fvm_movieclip_storage::Properties &metadata = instance->resource_result.object->properties;
        FVM_Value undefined;
        fvm_value_undefined(&undefined);
        metadata["name"] = metadata["type"] = metadata["size"] = undefined;
        metadata["creator"] = metadata["creationDate"] = metadata["modificationDate"] = undefined;
        metadata["$date"] = object(date);
        metadata[LoadedDataKey] = object(0);
        *out = instance;
    }
    return result;
}
}

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Construct a script FileReference in a SWF 8 or host context.
 * RU: Создать скриптовый FileReference в контексте SWF 8 или хоста. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *data)
{
    if (fvm_connections::origin(context).version < FVM_SWF_VERSION_8)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *instance = 0;
    const FVM_Result result = fvm_file::construct_reference(context, static_cast<FVM_Object *>(data), &instance);
    if (result == FVM_OK)
    {
        *out = object(instance);
    }
    return result;
}


/* EN: Read selected-file metadata fields. / RU: Прочитать сведения о выбранном файле. */
enum Metadata
{
    FILE_NAME, /* Display basename. */
    FILE_TYPE, /* Host-reported filename suffix. */
    FILE_SIZE, /* Selected or downloaded byte count. */
    FILE_CREATION_DATE, /* Date of file creation. */
    FILE_MODIFICATION_DATE, /* Date of last file modification. */
    FILE_CREATOR /* Optional creator string. */
};

const char *const metadata_names[] = {"name", "type", "size", "creationDate", "modificationDate", "creator"}; /* Private table slots indexed by Metadata. */


/* [GC:] EN: Read hidden metadata by field name without consulting script properties.
 * RU: Прочитать скрытые метаданные по имени без обращения к свойствам скрипта. */
template <Metadata key>
FVM_Result read_metadata(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *,
    FVM_Value *out, void *)
{
    const FVM_Result result = fvm_file::metadata(context, self, metadata_names[key], *out);
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* [GC:] EN: Convert an argument to copied terminated text for a host request.
 * RU: Преобразовать аргумент в скопированный текст для запроса хосту. */
FVM_Result text_arg(FVM_Context *context, const FVM_Value *value, fvm_detail::string &out)
{
    FVM_Value text;
    const FVM_Result result = fvm_exec_to_string(context, value, &text);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t size = fvm_value_string_size(&text);
    if (!size || std::memchr(text.string, 0, size))
    {
        return FVM_NOT_FOUND;
    }
    out = fvm_detail::string(text.string, size);
    return FVM_OK;
}


/* [GC:] EN: Validate a script operation and queue it at the explicit host.
 * A declined or unavailable chooser or transfer returns Boolean false.
 * RU: Проверить параметры и поставить операцию в очередь назначенного хоста.
 * При отказе или отсутствии диалога и транспорта вернуть Boolean false. */
template <unsigned int operation>
FVM_Result request(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
    fvm_file::State *file = fvm_file::state(context, self);
    FVM_AVM1FileBinding &host = context->avm1_file;
    if (!file || !host.callback || host.dispatching)
    {
        return FVM_OK;
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context);
    if (origin.version < FVM_SWF_VERSION_8)
    {
        return FVM_OK;
    }
    const bool browse = operation == FVM_AVM1_FILE_BROWSE;
    const bool upload = operation == FVM_AVM1_FILE_UPLOAD;
    if (!browse && !argc)
    {
        return FVM_OK;
    }
    fvm_detail::string url, name;
    FVM_Result result = browse ? FVM_OK : text_arg(context, args, url);
    if (result == FVM_OK && operation == FVM_AVM1_FILE_DOWNLOAD && argc > 1 && args[1].type != FVM_VALUE_UNDEFINED)
    {
        result = text_arg(context, args + 1, name);
    }
    if (result != FVM_OK)
    {
        return result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    if ((!name.empty() && !fvm_file::basename(name.c_str())) || !host.callback || host.dispatching ||
        (file->generation == host.generation && file->serial) ||
        (upload && (file->generation != host.generation || !file->selection)))
    {
        return FVM_OK;
    }
    FVM_AVM1FileRequest info = {operation, 0, upload ? file->selection : 0,
        origin.source.c_str(), url.c_str(), name.c_str(), browse && argc ? args : 0};
    return fvm_file::queue(context, self, *file, info, out);
}


/* [GC:] EN: Fence the current serial before asking the host to cancel it.
 * RU: Обезопасить текущий serial от новых событий до передачи отмены хосту. */
FVM_Result cancel(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    fvm_file::State *file = fvm_file::state(context, self);
    FVM_AVM1FileBinding &host = context->avm1_file;
    if (!file || !host.callback || host.dispatching || !file->serial || file->generation != host.generation)
    {
        return FVM_OK;
    }
    const FVM_AVM1FileRequest info = {FVM_AVM1_FILE_CANCEL, file->serial, 0, "", "", "", 0};
    file->serial = 0;
    const FVM_Result result = fvm_file::host_request(context, self, info);
    return result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED ? FVM_OK : result;
}


}


/* EN/RU: See the public contract in avm1_file_reference.h. / См. контракт в avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_set_file_host(FVM_Context *context, FVM_AVM1FileHost host, void *userdata)
{
    return fvm_avm1_set_file_host_ex(context, host, userdata, 0);
}


/* EN/RU: See the public contract in avm1_file_reference.h. / См. контракт в avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_set_file_host_ex(FVM_Context *context, FVM_AVM1FileHost host, void *userdata,
    unsigned int capabilities)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        (!host && (userdata || capabilities)) || (capabilities & ~(FVM_AVM1_FILE_CAP_LOAD | FVM_AVM1_FILE_CAP_SAVE)) ||
        context->avm1_file.dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm1_file.callback = host;
    context->avm1_file.userdata = userdata;
    context->avm1_file.capabilities = capabilities;
    ++context->avm1_file.generation;
    return FVM_OK;
}


/* EN/RU: See avm1_file_reference.h. / См. avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm2_file_save_view(FVM_Context *context, FVM_Object *self,
    unsigned long serial, const unsigned char **data, size_t *count)
{
    if (data)
    {
        *data = 0;
    }
    if (count)
    {
        *count = 0;
    }
    if (!context || !self || !serial || !data || !count || context->destroying ||
        context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_file::State *file = fvm_file::state(context, self);
    if (!file || !context->avm1_file.dispatching ||
        !(context->avm1_file.capabilities & FVM_AVM1_FILE_CAP_SAVE) || file->save_request != serial)
    {
        return FVM_NOT_FOUND;
    }
    *data = file->save_data;
    *count = file->save_count;
    return FVM_OK;
}


/* [GC:] EN/RU: See the public contract in avm1_file_reference.h. / См. контракт в avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_file_update(FVM_Context *context, FVM_Object *self, unsigned long serial,
    const FVM_AVM1FileUpdate *update)
{
    fvm_file::State *file = context ? fvm_file::state(context, self) : 0;
    if (!file || !serial || !update || context->destroying || context->gc_collecting ||
        context->gc_releasing || context->avm1_file.dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (file->serial != serial || file->generation != context->avm1_file.generation)
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const bool saving = file->operation == FVM_AVM1_FILE_SAVE;
        const bool transfer = file->operation == FVM_AVM1_FILE_UPLOAD || file->operation == FVM_AVM1_FILE_LOAD ||
            ((file->operation == FVM_AVM1_FILE_DOWNLOAD || saving) && file->selected);
        switch (update->event)
        {
        case FVM_AVM1_FILE_SELECTED:
            {
                const FVM_AVM1FileSelection entry = {update->selection, update->name, update->type, 0, update->total, 0, 0, 0};
                return fvm_avm1_file_select(context, self, serial, &entry);
            }
        case FVM_AVM1_FILE_OPENED:
            if (!transfer || file->opened)
            {
                return FVM_INVALID_ARGUMENT;
            }
            file->opened = true;
            return fvm_file::notify(context, self, "onOpen", 0);
        case FVM_AVM1_FILE_PROGRESS:
            if (!transfer || update->received < file->received || (update->total && update->total < update->received))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (saving && (!file->opened || update->total != file->save_total ||
                update->received > file->save_total))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (file->operation == FVM_AVM1_FILE_LOAD &&
                (static_cast<double>(update->total) != self->resource_result.object->properties.find("size")->second.number ||
                 update->received > update->total))
            {
                return FVM_INVALID_ARGUMENT;
            }
            file->received = update->received;
            return fvm_file::notify(context, self, "onProgress", 2, update->received, update->total);
        case FVM_AVM1_FILE_COMPLETED:
            if (!transfer || file->operation == FVM_AVM1_FILE_LOAD)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (saving && (!file->opened || update->total != file->save_total ||
                update->received != file->save_total))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (file->operation == FVM_AVM1_FILE_DOWNLOAD)
            {
                self->resource_result.object->properties.find("size")->second = number(static_cast<double>(update->total));
            }
            file->serial = 0;
            return fvm_file::notify(context, self, "onComplete", 0);
        case FVM_AVM1_FILE_CANCELLED:
            file->serial = 0;
            return fvm_file::notify(context, self, "onCancel", 0);
        case FVM_AVM1_FILE_IO_ERROR:
            file->serial = 0;
            return fvm_file::notify(context, self, "onIOError", 0);
        case FVM_AVM1_FILE_HTTP_ERROR:
            if (file->operation == FVM_AVM1_FILE_LOAD || saving)
            {
                return FVM_INVALID_ARGUMENT;
            }
            file->serial = 0;
            return fvm_file::notify(context, self, "onHTTPError", 1, update->http_status);
        case FVM_AVM1_FILE_DENIED:
            file->serial = 0;
            return fvm_file::notify(context, self, "onSecurityError", 0);
        default:
            return FVM_INVALID_ARGUMENT;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See avm1_file_reference.h. / См. avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_file_select(FVM_Context *context, FVM_Object *self,
    unsigned long serial, const FVM_AVM1FileSelection *entry)
{
    fvm_file::State *file = context ? fvm_file::state(context, self) : 0;
    if (!file || !serial || !entry || context->destroying || context->gc_collecting ||
        context->gc_releasing || context->avm1_file.dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (file->serial != serial || file->generation != context->avm1_file.generation)
    {
        return FVM_NOT_FOUND;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const FVM_Result result = fvm_file::apply_selection(context, self, *file, *entry);
        return result == FVM_OK ? fvm_file::notify(context, self, "onSelect", 0) : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See avm1_file_reference.h. / См. avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_file_live_selections(FVM_Context *context, const unsigned long *tokens,
    unsigned char *live, size_t count)
{
    if (!context || (count && (!tokens || !live)) || context->destroying || context->gc_collecting ||
        context->gc_releasing || context->avm1_file.dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!count)
    {
        return FVM_OK;
    }
    std::memset(live, 0, count);
    for (size_t i = 0; i < context->objects.size(); ++i)
    {
        const fvm_file::State *file = fvm_file::state(context, context->objects[i]);
        if (!file || !file->selection || file->generation != context->avm1_file.generation)
        {
            continue;
        }
        for (size_t j = 0; j < count; ++j)
        {
            if (tokens[j] == file->selection)
            {
                live[j] = 1;
            }
        }
    }
    return FVM_OK;
}


const fvm_connections::Binding fvm_file_bindings[] = { /* Constructor, methods, getters and terminator. */
    {5410, "FileReference", construct},
    {5411, "browse", request<FVM_AVM1_FILE_BROWSE>},
    {5412, "upload", request<FVM_AVM1_FILE_UPLOAD>},
    {5413, "download", request<FVM_AVM1_FILE_DOWNLOAD>},
    {5414, "cancel", cancel},
    {5415, "name", read_metadata<FILE_NAME>},
    {5416, "type", read_metadata<FILE_TYPE>},
    {5417, "size", read_metadata<FILE_SIZE>},
    {5418, "creationDate", read_metadata<FILE_CREATION_DATE>},
    {5419, "modificationDate", read_metadata<FILE_MODIFICATION_DATE>},
    {5420, "creator", read_metadata<FILE_CREATOR>},
    {0, 0, 0}
};


/* [GC:] EN/RU: See host_services.hpp. / См. host_services.hpp. */
FVM_Result fvm_file_reference_stage(FVM_Context *context, FVM_Object *flash, fvm_movieclip_storage::Properties &globals)
{
    const size_t method_count = 5; /* Number of constructor and method entries. */
    FVM_Object *space = 0, *klass = 0, *capture = 0;
    FVM_Result result = fvm_object_create(context, &space);
    if (result == FVM_OK)
    {
        fvm_connections::Properties staged;
        staged["Object"] = globals["Object"];
        staged["Function"] = globals["Function"];
        result = fvm_connections::stage(context, staged, "FileReference", fvm_file_bindings,
            method_count, false, &klass);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &capture);
    }
    if (result == FVM_OK)
    {
        const unsigned int flags = FVM_PROPERTY_BUILTIN_FLAGS | FVM_HOST_SERVICES_VERSION;
        FVM_Object *prototype = klass->properties.find("prototype")->second.object;
        for (const fvm_connections::Binding *getter = fvm_file_bindings + method_count; getter->id; ++getter)
        {
            prototype->accessors[getter->name].getter = getter->callback;
            prototype->attributes[getter->name] = flags | FVM_PROPERTY_READ_ONLY;
        }
        space->prototype = globals["Object"].object->properties["prototype"].object;
        space->properties["FileReference"] = object(klass);
        space->attributes["FileReference"] = flags;
        capture->properties["$class"] = object(klass);
        capture->properties["$date"] = globals["Date"];
        klass->constructable.root = capture;
        klass->constructable.userdata = capture;
        klass->invocable = klass->constructable;
        result = fvm_file_reference_list_stage(context, space, klass, globals);
        if (result == FVM_OK)
        {
            flash->properties["net"] = object(space);
            flash->attributes["net"] = flags;
        }
    }
    return result;
}
