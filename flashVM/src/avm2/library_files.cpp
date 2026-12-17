/* Copyright (c) 2026 bhgv
 * [GC:] EN: Translate AS3 file requests and completion events at the owner boundary.
 * RU: Преобразовывать запросы и события передачи AS3 на границе с файловой службой.
 */
#include "library_files.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "service_events.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/file_reference_state.hpp"
#include "flashvm/avm1_file_reference.h"
#include <cstring>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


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
