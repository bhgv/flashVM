/* Copyright (c) 2026 bhgv
 * EN: AVM1 FileReference and the explicit chooser and transfer host lifecycle.
 * RU: FileReference AVM1 и жизненный цикл выбора и передачи через хост.
 */
#include "host_services.hpp"
#include "connection/connections.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/optional_method.hpp"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/broadcaster.h"
#include <climits>
#include <cstring>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Store request identities and the binding that chose the active file.
 * RU: Хранить номера запросов и поколение хоста, выдавшего выбранный файл. */
struct FileState
{
    unsigned long serial;     /* Current pending operation, zero when idle. */
    unsigned long generation; /* Host generation owning the file and request. */
    unsigned long selection;  /* Opaque user-approved file token. */
    unsigned int operation;   /* Pending browse, upload or download. */
    bool selected;            /* The pending download already delivered onSelect. */
    bool opened;              /* The transfer already delivered onOpen. */
    size_t received;          /* Greatest observed progress count. */


    /* EN: Start without a file or pending request. / RU: Начать без файла и запроса. */
    FileState() : serial(0), generation(0), selection(0), operation(0), selected(false), opened(false), received(0)
    {
    }
};


/* EN: Fence a host request against synchronous delivery and replacement.
 * RU: Защитить запрос хосту от синхронной доставки и замены обработчика. */
class HostRequest
{
    FVM_AVM1FileBinding &host_; /* Borrows the binding during one request. */
    HostRequest(const HostRequest &);
    HostRequest &operator=(const HostRequest &);

  public:


    /* EN: Mark host busy. / RU: Пометить хост как занятый. */
    explicit HostRequest(FVM_AVM1FileBinding &host) : host_(host)
    {
        host_.dispatching = true;
    }


    /* EN: Release the dispatch flag. / RU: Снять флаг вызова. */
    ~HostRequest()
    {
        host_.dispatching = false;
    }
};


/* EN: Read private FileReference state from a same-context receiver.
 * RU: Прочитать состояние FileReference у получателя из того же контекста. */
FileState *state(FVM_Context *context, FVM_Object *self)
{
    return self && self->owner == context && self->resource_kind == FVM_RESOURCE_FILE_REFERENCE ?
        static_cast<FileState *>(self->resource) : 0;
}


/* EN: Release state without calling the host from the collector.
 * RU: Освободить состояние без вызова контейнера из сборщика мусора. */
void release(void *data)
{
    delete static_cast<FileState *>(data);
}


/* [GC:] EN: Construct a FileReference with the captured class prototype and listener list.
 * RU: Создать FileReference с прототипом захваченного класса и списком слушателей. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *data)
{
    if (fvm_connections::origin(context).version < FVM_SWF_VERSION_8)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *instance = 0, *prototype = 0;
    FVM_Result result = private_object(static_cast<FVM_Object *>(data), "prototype", prototype);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &instance);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    instance->prototype = prototype;
    result = fvm_broadcaster_initialize(context, instance);
    if (result != FVM_OK)
    {
        return result;
    }
    FileState *file = new (std::nothrow) FileState;
    if (!file)
    {
        return FVM_OUT_OF_MEMORY;
    }
    instance->resource_kind = FVM_RESOURCE_FILE_REFERENCE;
    instance->resource = file;
    instance->release_resource = release;
    FVM_Object *metadata = 0;
    result = fvm_object_create(context, &metadata);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value undefined;
    fvm_value_undefined(&undefined);
    metadata->properties["name"] = metadata->properties["type"] = metadata->properties["size"] = undefined;
    instance->resource_result = object(metadata);
    instance->resource_result_valid = true;
    *out = object(instance);
    return FVM_OK;
}


enum Metadata
{
    FILE_NAME, /* Display basename. */
    FILE_TYPE, /* Host-reported filename suffix. */
    FILE_SIZE  /* Selected or downloaded byte count. */
};

const char *const metadata_names[] = {"name", "type", "size"}; /* Private table slots indexed by Metadata. */


/* [GC:] EN: Read hidden metadata by field name without consulting script properties.
 * RU: Прочитать скрытые метаданные по имени без обращения к свойствам скрипта. */
template <Metadata key>
FVM_Result read_metadata(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *,
    FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (state(context, self))
    {
        return field(self->resource_result.object, metadata_names[key], *out);
    }
    return FVM_OK;
}


/* EN: Reject paths in a basename supplied by the script or chooser.
 * RU: Отклонить путь в имени файла, полученном от скрипта или диалога. */
bool basename(const char *text)
{
    return *text && std::strcmp(text, ".") && std::strcmp(text, "..") &&
        !std::strchr(text, '/') && !std::strchr(text, '\\') && !std::strchr(text, ':');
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
    FileState *file = state(context, self);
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
    if ((!name.empty() && !basename(name.c_str())) || !host.callback || host.dispatching ||
        (file->generation == host.generation && file->serial) ||
        (upload && (file->generation != host.generation || !file->selection)))
    {
        return FVM_OK;
    }
    if (host.serial == ULONG_MAX)
    {
        return FVM_UNSUPPORTED;
    }

    FVM_AVM1FileRequest info = {operation, ++host.serial, upload ? file->selection : 0,
        origin.source.c_str(), url.c_str(), name.c_str(), browse && argc ? args : 0};
    HostRequest dispatch(host);
    result = host.callback(context, self, &info, host.userdata);
    if (result == FVM_OK)
    {
        if (file->generation != host.generation)
        {
            file->selection = 0;
        }
        file->serial = info.serial;
        file->generation = host.generation;
        file->operation = operation;
        file->selected = false;
        file->opened = false;
        file->received = 0;
        fvm_value_boolean(out, 1);
    }
    return result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED ? FVM_OK : result;
}


/* [GC:] EN: Fence the current serial before asking the host to cancel it.
 * RU: Обезопасить текущий serial от новых событий до передачи отмены хосту. */
FVM_Result cancel(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    FileState *file = state(context, self);
    FVM_AVM1FileBinding &host = context->avm1_file;
    if (!file || !host.callback || host.dispatching || !file->serial || file->generation != host.generation)
    {
        return FVM_OK;
    }
    const FVM_AVM1FileRequest info = {FVM_AVM1_FILE_CANCEL, file->serial, 0, "", "", "", 0};
    file->serial = 0;
    HostRequest dispatch(host);
    const FVM_Result result = host.callback(context, self, &info, host.userdata);
    return result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED ? FVM_OK : result;
}


/* [GC:] EN: Deliver one FileReference event with the receiver and optional progress fields.
 * RU: Передать событие FileReference с получателем и необязательными полями прогресса. */
FVM_Result notify(FVM_Context *context, FVM_Object *self, const char *event,
    unsigned int count, double a = 0, double b = 0)
{
    FVM_Value values[4];
    FVM_Result result = fvm_value_string(&values[0], event);
    if (result == FVM_OK)
    {
        values[1] = object(self);
        values[2] = number(a);
        values[3] = number(b);
        result = fvm_object_call_optional_args(context, self, "broadcastMessage", count + 2, values);
    }
    return result;
}


/* [GC:] EN: Publish metadata only after copying the entire selected-file view.
 * RU: Опубликовать метаданные после копирования данных о выбранном файле. */
FVM_Result selected(FVM_Context *context, FVM_Object *self, FileState &file, const FVM_AVM1FileUpdate &update)
{
    if (file.selected || file.operation == FVM_AVM1_FILE_UPLOAD ||
        !update.selection || !update.name || !basename(update.name))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value name, type;
    FVM_Result result = fvm_value_string(&name, update.name);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_undefined(&type);
    if (update.type && (result = fvm_value_string(&type, update.type)) != FVM_OK)
    {
        return result;
    }
    result = fvm_native_result(context, FVM_OK, &name);
    if (result == FVM_OK)
    {
        result = fvm_native_result(context, FVM_OK, &type);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_movieclip_storage::Properties &metadata = self->resource_result.object->properties;
    metadata.find("name")->second = name;
    metadata.find("type")->second = type;
    metadata.find("size")->second = number(static_cast<double>(update.total));
    file.selection = update.selection;
    file.selected = true;
    if (file.operation == FVM_AVM1_FILE_BROWSE)
    {
        file.serial = 0;
    }
    return notify(context, self, "onSelect", 0);
}
}


/* EN/RU: See the public contract in avm1_file_reference.h. / См. контракт в avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_set_file_host(FVM_Context *context, FVM_AVM1FileHost host, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        (!host && userdata) || context->avm1_file.dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm1_file.callback = host;
    context->avm1_file.userdata = userdata;
    ++context->avm1_file.generation;
    return FVM_OK;
}


/* [GC:] EN/RU: See the public contract in avm1_file_reference.h. / См. контракт в avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm1_file_update(FVM_Context *context, FVM_Object *self, unsigned long serial,
    const FVM_AVM1FileUpdate *update)
{
    FileState *file = context ? state(context, self) : 0;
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
        const bool transfer = file->operation == FVM_AVM1_FILE_UPLOAD ||
            (file->operation == FVM_AVM1_FILE_DOWNLOAD && file->selected);
        switch (update->event)
        {
        case FVM_AVM1_FILE_SELECTED:
            return selected(context, self, *file, *update);
        case FVM_AVM1_FILE_OPENED:
            if (!transfer || file->opened)
            {
                return FVM_INVALID_ARGUMENT;
            }
            file->opened = true;
            return notify(context, self, "onOpen", 0);
        case FVM_AVM1_FILE_PROGRESS:
            if (!transfer || update->received < file->received || (update->total && update->total < update->received))
            {
                return FVM_INVALID_ARGUMENT;
            }
            file->received = update->received;
            return notify(context, self, "onProgress", 2, update->received, update->total);
        case FVM_AVM1_FILE_COMPLETED:
            if (!transfer)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (file->operation == FVM_AVM1_FILE_DOWNLOAD)
            {
                self->resource_result.object->properties.find("size")->second = number(static_cast<double>(update->total));
            }
            file->serial = 0;
            return notify(context, self, "onComplete", 0);
        case FVM_AVM1_FILE_CANCELLED:
            file->serial = 0;
            return notify(context, self, "onCancel", 0);
        case FVM_AVM1_FILE_IO_ERROR:
            file->serial = 0;
            return notify(context, self, "onIOError", 0);
        case FVM_AVM1_FILE_HTTP_ERROR:
            file->serial = 0;
            return notify(context, self, "onHTTPError", 1, update->http_status);
        case FVM_AVM1_FILE_DENIED:
            file->serial = 0;
            return notify(context, self, "onSecurityError", 0);
        default:
            return FVM_INVALID_ARGUMENT;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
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
    {0, 0, 0}
};


/* [GC:] EN/RU: See host_services.hpp. / См. host_services.hpp. */
FVM_Result fvm_file_reference_stage(FVM_Context *context, FVM_Object *flash, fvm_movieclip_storage::Properties &globals)
{
    const size_t method_count = 5; /* Number of constructor and method entries. */
    FVM_Object *space = 0, *klass = 0;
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
        flash->properties["net"] = object(space);
        flash->attributes["net"] = flags;
    }
    return result;
}
