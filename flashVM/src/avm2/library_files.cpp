/* Copyright (c) 2026 bhgv
 * [GC:] EN: Translate AS3 file requests and completion events at the owner boundary.
 * RU: Преобразовывать запросы и события передачи AS3 на границе с файловой службой.
 */
#include "library_files.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "amf3_ids.h"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "xml_value.hpp"
#include "domain_resource.hpp"
#include "library_services.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "service_events.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../swf/format_constants.h"
#include <new>
#include "../standard/file_reference_state.hpp"
#include "flashvm/avm1_file_reference.h"
#include <cstring>
#include <algorithm>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
const unsigned int FileSequenceError = 2037; /* EN/RU: Wrong operation order / Неверный порядок вызовов. */
const unsigned int FileBusyError = 2174; /* EN/RU: Concurrent operation / Параллельная операция. */
const unsigned int FileIOError = 2038; /* EN/RU: Read unavailable / Чтение недоступно. */
}


/* EN/RU: See library_files.hpp. / См. library_files.hpp. */
bool file_load_member(const FVM_Value &name)
{
    return core_name(name, "load") || core_name(name, "data") || core_name(name, "save");
}


/* EN/RU: See library_files.hpp. / См. library_files.hpp. */
bool file_load_supported(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie && movie->swf_version >= FVM_SWF_VERSION_10;
}


/* EN/RU: See library_files.hpp. / См. library_files.hpp. */
FVM_Result file_metadata(FVM_Object &target, const char *key, FVM_Value &out)
{
    return fvm_file::metadata(target.owner, &target, key, out);
}


/* [GC:] EN/RU: See library_files.hpp. / См. library_files.hpp. */
FVM_Result file_data(FVM_Object &target, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    if (!fvm_file::state(context, &target))
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Value &data = target.resource_result.object->properties.find(fvm_file::LoadedDataKey)->second;
    if (!byte_array(context, data))
    {
        return raise_error(context, NativeError, "FileReference has no loaded data", FileSequenceError);
    }
    out = data;
    return FVM_OK;
}


/* [GC:] EN/RU: See library_files.hpp. / См. library_files.hpp. */
FVM_Result file_load(FVM_Object &target, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    fvm_file::State *file = fvm_file::state(context, &target);
    FVM_AVM1FileBinding &host = context->avm1_file;
    fvm_value_undefined(&out);
    if (file && file->generation == host.generation && file->serial)
    {
        return raise_error(context, NativeError, "FileReference is busy", FileBusyError);
    }
    if (!file || file->generation != host.generation || !file->selection)
    {
        return raise_error(context, NativeError, "FileReference requires an approved selection", FileSequenceError);
    }
    if (!host.callback || host.dispatching || !(host.capabilities & FVM_AVM1_FILE_CAP_LOAD))
    {
        return raise_error(context, NativeIOError, "File load host is unavailable", FileIOError);
    }

    /* EN: Bound the selected file before asking the host; no path is exposed.
     * RU: Ограничить выбранный файл до обращения к хосту; путь не передаётся. */
    const FVM_Value &size = target.resource_result.object->properties.find("size")->second;
    if (size.type != FVM_VALUE_NUMBER || !(size.number >= 0) || size.number > byte_array_limit(context))
    {
        return raise_error(context, NativeIOError, "Selected file exceeds the ByteArray limit", FileIOError);
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context);
    FVM_AVM1FileRequest info = {FVM_AVM1_FILE_LOAD, 0, file->selection, origin.source.c_str(), "", "", 0};
    FVM_Value accepted;
    fvm_value_boolean(&accepted, false);
    const FVM_Result result = fvm_file::queue(context, &target, *file, info, &accepted);
    return result == FVM_OK && !accepted.boolean ?
        raise_error(context, NativeIOError, "File load host declined the request", FileIOError) : result;
}


/* [GC:] EN/RU: See library_files.hpp. / См. library_files.hpp. */
FVM_Result file_save(FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    FVM_AVM1FileBinding &host = context->avm1_file;
    fvm_value_undefined(&out);
    fvm_file::State *file = fvm_file::state(context, &target);
    if (!file || (file->generation == host.generation && file->serial))
    {
        return raise_error(context, NativeError, "FileReference is busy", FileBusyError);
    }
    if (!host.callback || host.dispatching || !(host.capabilities & FVM_AVM1_FILE_CAP_SAVE))
    {
        return raise_error(context, NativeIOError, "File save host is unavailable", FileIOError);
    }

    /* EN: Root the source and converted name: String conversion can execute script.
     * RU: Удержать источник и преобразуемое имя: преобразование String может исполнить скрипт. */
    fvm_detail::vector<FVM_Value> values(2);
    values[0] = args[0];
    values[1] = count > 1 ? args[1] : object(0);
    FVM_ValueVectorRootScope rooted(context, values);
    fvm_detail::string name;
    if (count > 1)
    {
        const FVM_Result converted = coerce(context, values[1], StringType);
        if (converted != FVM_OK)
        {
            return converted;
        }
        if (values[1].type == FVM_VALUE_STRING)
        {
            name = fvm_detail::string(values[1].string, fvm_value_string_size(&values[1]));
        }
    }
    for (size_t i = 0; i < name.size(); ++i)
    {
        const unsigned char ch = static_cast<unsigned char>(name[i]);
        if (ch < 32U || ch == 127U)
        {
            return raise_error(context, NativeArgumentError, "Invalid file save name", 2004);
        }
    }
    if (!name.empty() && !fvm_file::basename(name.c_str()))
    {
        return raise_error(context, NativeArgumentError, "Invalid file save name", 2004);
    }

    /* EN: Capture the visible data independent of ByteArray.position or later edits.
     * RU: Снять видимые данные независимо от ByteArray.position и последующих правок. */
    FVM_ExecutionWorkScope work(context);
    const ByteArray *bytes = byte_array(context, values[0]);
    if (xml_value(context, values[0]) && values[0].object->resource_kind == FVM_RESOURCE_AVM2_XML)
    {
        FVM_Value text;
        const FVM_Result formatted = xml_format(*values[0].object, true, work, text);
        if (formatted != FVM_OK)
        {
            return formatted;
        }
        values[0] = text;
    }
    if (!bytes && values[0].type != FVM_VALUE_STRING)
    {
        return raise_error(context, NativeArgumentError, "File save expects String, ByteArray or XML", 2004);
    }
    Bytes snapshot;
    FVM_Result result;
    if (bytes)
    {
        ByteArrayReadAccess access(*bytes);
        const Bytes &source = access.data();
        const size_t size = std::min(bytes->read_end, source.size());
        result = resize_amf_bytes(work, snapshot, size, byte_array_limit(context));
        if (result == FVM_OK && size)
        {
            std::memcpy(snapshot.begin(), source.begin(), size);
        }
    }
    else
    {
        const size_t size = fvm_value_string_size(&values[0]);
        result = resize_amf_bytes(work, snapshot, size, byte_array_limit(context));
        if (result == FVM_OK && size)
        {
            store_byte_utf8(snapshot.begin(), values[0].string, size);
        }
    }
    if (result != FVM_OK)
    {
        return result;
    }

    /* EN: Name coercion can start another operation or change the host; recheck.
     * RU: Преобразование имени может начать операцию или сменить хост; проверить ещё раз. */
    if (file->generation == host.generation && file->serial)
    {
        return raise_error(context, NativeError, "FileReference is busy", FileBusyError);
    }
    if (!host.callback || host.dispatching || !(host.capabilities & FVM_AVM1_FILE_CAP_SAVE))
    {
        return raise_error(context, NativeIOError, "File save host is unavailable", FileIOError);
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context);
    FVM_AVM1FileRequest info = {FVM_AVM1_FILE_SAVE, 0, 0, origin.source.c_str(), "", name.c_str(), 0};
    FVM_Value accepted;
    fvm_value_boolean(&accepted, false);
    result = fvm_file::queue(context, &target, *file, info, &accepted, snapshot.size() ? snapshot.begin() : 0, snapshot.size());
    return result == FVM_OK && !accepted.boolean ?
        raise_error(context, NativeIOError, "File save host declined the request", FileIOError) : result;
}


/* [GC:] EN/RU: See library_files.hpp. / См. library_files.hpp. */
FVM_Result file_transfer(FVM_Object &target, bool upload, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    if (args[0].type == FVM_VALUE_NULL)
    {
        return raise_error(context, NativeTypeError, "FileReference requires a URLRequest", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    if (args[0].type != FVM_VALUE_OBJECT || args[0].object->resource_kind != FVM_RESOURCE_AVM2_URL_REQUEST)
    {
        return raise_error(context, NativeTypeError, "Expected URLRequest", FVM_AVM2_COERCION_ERROR);
    }
    FVM_Value url, method, data, digest;
    FVM_Object *request = args[0].object;
    if (field(request, "url", url) != FVM_OK || field(request, "method", method) != FVM_OK ||
        field(request, "data", data) != FVM_OK || field(request, "digest", digest) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (url.type != FVM_VALUE_STRING || !fvm_value_string_size(&url) ||
        std::memchr(url.string, 0, fvm_value_string_size(&url)))
    {
        return raise_error(context, NativeArgumentError, "Invalid file transfer URL", 2004);
    }
    if (data.type != FVM_VALUE_NULL || digest.type != FVM_VALUE_NULL ||
        (!upload && !core_name(method, "GET") && !core_name(method, "get")))
    {
        return raise_error(context, NativeArgumentError, "The file transfer host does not support these request options", 2008);
    }

    /* [GC:] EN: Copy the URL before name conversion can run script and mutate the request.
     * RU: Скопировать URL до преобразования имени, которое может вызвать скрипт и поменять запрос. */
    const fvm_detail::string path(url.string, fvm_value_string_size(&url));
    fvm_detail::vector<FVM_Value> name(1);
    name[0] = object(0);
    FVM_ValueVectorRootScope rooted(context, name);
    if (count > 1)
    {
        name[0] = args[1];
        const FVM_Result result = coerce(context, name[0], StringType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const size_t size = fvm_value_string_size(&name[0]);
    const char *text = name[0].type == FVM_VALUE_STRING ? name[0].string : "";
    const fvm_detail::string field_name(text, size);
    if ((upload && count > 1 && !size) || std::memchr(text, 0, size) ||
        (!upload && size && !fvm_file::basename(field_name.c_str())))
    {
        return raise_error(context, NativeArgumentError, "Invalid transfer name", 2004);
    }
    for (size_t i = 0; upload && i < size; ++i)
    {
        const unsigned char ch = static_cast<unsigned char>(text[i]);
        if (ch < 32U || ch == 127U || ch == '"' || ch == '\\')
        {
            return raise_error(context, NativeArgumentError, "Invalid upload field name", 2004);
        }
    }

    fvm_file::State *file = fvm_file::state(context, &target);
    FVM_AVM1FileBinding &host = context->avm1_file;
    if (!file || (file->generation == host.generation && file->serial) ||
        (upload && (file->generation != host.generation || !file->selection)))
    {
        return raise_error(context, NativeIllegalOperationError, "FileReference is busy or has no file selection", 2176);
    }
    if (!host.callback || host.dispatching)
    {
        return raise_error(context, NativeIOError, "File transfer host is unavailable", 2038);
    }
    const fvm_connections::Origin origin = fvm_connections::origin(context);
    FVM_AVM1FileRequest info = {upload ? FVM_AVM1_FILE_UPLOAD : FVM_AVM1_FILE_DOWNLOAD,
        0, upload ? file->selection : 0, origin.source.c_str(), path.c_str(), field_name.c_str(), 0};
    FVM_Value accepted;
    fvm_value_boolean(&accepted, false);
    const FVM_Result result = fvm_file::queue(context, &target, *file, info, &accepted);
    fvm_value_undefined(&out);
    return result == FVM_OK && !accepted.boolean ?
        raise_error(context, NativeIOError, "The file transfer host declined the request", 2038) : result;
}


/* [GC:] EN/RU: See library_files.hpp. / См. library_files.hpp. */
FVM_Result file_event(FVM_Object &target, const char *event, double a, double b)
{
    if (!std::strcmp(event, "onProgress"))
    {
        const FVM_Value loaded = number(a), total = number(b);
        return service_event(target, NativeProgressEvent, "progress", &loaded, &total);
    }
    if (!std::strcmp(event, "onHTTPError"))
    {
        const FVM_Value status = number(a);
        return service_event(target, NativeHTTPStatusEvent, "httpStatus", &status);
    }
    const struct Event
    {
        const char *legacy;  /* Native owner notification. */
        const char *type;    /* AS3 event type. */
        GlobalNative klass;  /* AS3 event class. */
    } events[] = {
        {"onIOError", "ioError", NativeIOErrorEvent},
        {"onSecurityError", "securityError", NativeSecurityErrorEvent},
        {"onSelect", "select", NativeEvent},
        {"onOpen", "open", NativeEvent},
        {"onComplete", "complete", NativeEvent},
        {"onCancel", "cancel", NativeEvent}
    };
    for (size_t i = 0; i < sizeof(events) / sizeof(*events); ++i)
    {
        if (!std::strcmp(event, events[i].legacy))
        {
            return service_event(target, events[i].klass, events[i].type);
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See avm1_file_reference.h. / См. avm1_file_reference.h. */
extern "C" FVM_Result fvm_avm2_file_load_complete(FVM_Context *context, FVM_Object *target,
    unsigned long serial, const unsigned char *data, size_t count)
{
    using namespace fvm_avm2;
    fvm_file::State *file = context ? fvm_file::state(context, target) : 0;
    if (!file || !serial || (count && !data) || context->destroying || context->gc_collecting ||
        context->gc_releasing || context->avm1_file.dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (file->serial != serial || file->generation != context->avm1_file.generation)
    {
        return FVM_NOT_FOUND;
    }
    if (file->operation != FVM_AVM1_FILE_LOAD || service_value_id(context, target) != NativeFileReference ||
        !(context->avm1_file.capabilities & FVM_AVM1_FILE_CAP_LOAD))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value &size = target->resource_result.object->properties.find("size")->second;
    if (file->received > count || size.type != FVM_VALUE_NUMBER || size.number != static_cast<double>(count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (count > byte_array_limit(context))
    {
        return FVM_OUT_OF_MEMORY;
    }

    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_ObjectRootScope retained(context, target);
        FVM_ExecutionWorkScope work(context);
        FVM_Value value;
        FVM_Result result = new_byte_array(context, FVM_AMF_ENCODING_3, value);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope buffer(context, value.object);
        ByteArray *bytes = byte_array(context, value);
        result = resize_amf_bytes(work, bytes->data, count, byte_array_limit(context));
        if (result != FVM_OK)
        {
            return result;
        }
        if (count)
        {
            std::memcpy(bytes->data.begin(), data, count);
        }
        /* [GC:] EN: Publish bytes and retire the serial before any script callback.
         * RU: Опубликовать байты и закрыть serial до любого вызова скрипта. */
        target->resource_result.object->properties.find(fvm_file::LoadedDataKey)->second = value;
        file->serial = 0;
        return fvm_file::notify(context, target, "onComplete", 0);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
