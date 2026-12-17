/* Copyright (c) 2026 bhgv
 * EN: Queue standard data loads and deliver progress and completion on the context owner.
 * RU: Постановка стандартных загрузок в очередь, доставка прогресса и результата владельцу.
 */
#include "data_internal.hpp"
#include "flashvm/gc.h"
#include "../connection/net_stream.hpp"
#include "../connection/net_video_access.hpp"
#include "../connection/net_remoting.hpp"
#include "../connection/rtmp_session.hpp"
#include "../connection/rtmp_uri.h"
#include "../linked_sound.hpp"
#include "../xml/xml_internal.hpp"
#include "../../core/native_call_guard.hpp"
#include "../../avm2/library_sound_id3.hpp"
#include "../../swf/import_assets.hpp"
#include "../../core/optional_method.hpp"
#include "../../core/string_internal.hpp"
#include "flashvm/property.h"
#include "flashvm/stage.h"
#include <cstring>
#include <new>

namespace
{
const char state_key[] = "$dataState"; /* Own private request state, retained in the object graph. */
const unsigned long serial_max = 4294967295UL; /* Portable request serial bound. */
const unsigned int http_status_version = 0x1000U; /* HTTP status events are visible in SWF8. */
const unsigned int http_status_min = 100U;       /* First protocol response code. */
}

namespace fvm_data
{

/* [GC:] EN: Read private managed request state only from an owner-context object.
 * RU: Прочитать закрытое состояние запроса только у объекта своего контекста. */
FVM_Object *state(FVM_Context *context, FVM_Object *object)
{
    FVM_Object *data = object && object->owner == context ? fvm_xml::edge(object, state_key) : 0;
    return data && data->owner == context ? data : 0;
}
}

namespace
{
using fvm_data::state;


/* [GC:] EN: Overrideable load method for either class, accepting a URL as the first argument.
 * RU: Переопределяемый метод load обоих классов, URL передаётся первым аргументом. */
FVM_Result load(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
    if (!argc || !state(context, self))
    {
        return FVM_OK;
    }
    FVM_Value url;
    const FVM_Result result = fvm_exec_to_string(context, argv, &url);
    return result == FVM_OK ? fvm_data::request(context, self, url, out) : result;
}


/* [GC:] EN: Return the current received or final total bytes, undefined before a load.
 * RU: Вернуть принятое или полное число байтов, до загрузки вернуть undefined. */
template <bool total>
FVM_Result byte_count(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = state(context, self);
    if (data)
    {
        const fvm_xml::Properties::const_iterator value = data->properties.find(total ? "total" : "received");
        if (value != data->properties.end())
        {
            *out = value->second;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Default onData decodes a counted body before dispatching onLoad(success).
 * A script replacement for onData receives the original input and bypasses this callback.
 * RU: Стандартный onData разбирает тело и вызывает onLoad(success). Скрипт может
 * заменить onData и получить исходное тело без стандартного разбора. */
FVM_Result on_data(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *, void *)
{
    if (!state(context, self))
    {
        return FVM_OK;
    }
    bool success = argc && argv[0].type == FVM_VALUE_STRING;
    if (success)
    {
        const FVM_Result result = fvm_xml::state(context, self) ? fvm_xml::parse(context, self, argv[0]) :
            fvm_data::decode_form(context, self, argv[0].string, fvm_string_size(argv[0]));
        if (result != FVM_OK && result != FVM_INVALID_ARGUMENT && result != FVM_UNSUPPORTED)
        {
            return result;
        }
        success = result == FVM_OK;
    }
    FVM_Value value;
    fvm_value_boolean(&value, success);
    return fvm_object_call_optional_args(context, self, "onLoad", 1, &value);
}


/* EN: Default empty onLoad event. / RU: Стандартный пустой обработчик onLoad. */
FVM_Result on_load(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    return FVM_OK;
}


/* EN: Default HTTP status handler on the receiving data object.
 * RU: Пустой обработчик HTTP-статуса на объекте-получателе. */
FVM_Result on_http_status(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *)
{
    return FVM_OK;
}


/* [GC:] EN: Submit the XML document body and deliver the response to argv[1].
 * RU: Отправить тело XML-документа и доставить ответ объекту argv[1]. */
FVM_Result send_xml(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
    FVM_Value *out, void *)
{
    fvm_value_boolean(out, 0);
    if (argc < 2 || argv[1].type != FVM_VALUE_OBJECT || !state(context, self))
    {
        return FVM_OK;
    }
    FVM_Value url, body;
    FVM_Result result = fvm_exec_to_string(context, argv, &url);
    if (result == FVM_OK)
    {
        result = fvm_xml::stringify(context, self, &body);
    }
    return result == FVM_OK ? fvm_data::post(context, self, argv[1].object, url, body, out) : result;
}


/* EN: Bind methods and stable graph IDs by name. / RU: Привязка методов и ID по имени. */
struct Binding
{
    unsigned long id;            /* Stable serialized callback ID. */
    const char *name;            /* Public prototype method name. */
    FVM_NativeFunction callback; /* C-native method implementation. */
    unsigned int flags;         /* Version flags for both XML and LoadVars. */
};

const Binding bindings[] = { /* Common data callbacks, append without renumbering. */
    {4950, "load", load, 0},
    {4951, "getBytesLoaded", byte_count<false>, 0},
    {4952, "getBytesTotal", byte_count<true>, 0},
    {4953, "onData", on_data, 0},
    {4954, "onLoad", on_load, 0},
    {4955, "addRequestHeader", fvm_data::add_header, 0},
    {4956, "onHTTPStatus", on_http_status, http_status_version}};
const unsigned long send_xml_id = 4957U; /* Stable XML.sendAndLoad method ID. */
}

namespace fvm_data
{


/* [GC:] EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_Result initialize(FVM_Context *context, FVM_Object *object)
{
    FVM_Object *data = 0;
    const FVM_Result result = fvm_object_create(context, &data);
    if (result == FVM_OK)
    {
        FVM_Value undefined;
        fvm_value_undefined(&undefined);
        data->properties["serial"] = fvm_xml::number(0);
        data->properties["received"] = undefined;
        data->properties["total"] = undefined;
        object->properties["loaded"] = undefined;
        object->properties[state_key] = fvm_xml::object(data);
        object->attributes["loaded"] = FVM_PROPERTY_BUILTIN_FLAGS;
        object->attributes[state_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    return result;
}


/* [GC:] EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
void bind(FVM_Object *prototype, bool xml)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        prototype->methods[bindings[i].name].callback = bindings[i].callback;
        const unsigned int version = xml && (i == 1 || i == 2 || bindings[i].callback == add_header) ?
            FVM_LOADVARS_CLASS_VERSION : 0;
        prototype->attributes[bindings[i].name] = FVM_PROPERTY_BUILTIN_FLAGS | version | bindings[i].flags;
    }
    if (xml)
    {
        prototype->methods["sendAndLoad"].callback = send_xml;
        prototype->attributes["sendAndLoad"] = FVM_PROPERTY_BUILTIN_FLAGS;
    }
}


/* [GC:] EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_Result request(FVM_Context *context, FVM_Object *target, const FVM_Value &url, FVM_Value *out,
    const FVM_AVM1DataRequestInfo *post, unsigned int get_flags)
{
    fvm_value_boolean(out, 0);
    FVM_Object *data = state(context, target);
    const size_t size = fvm_string_size(url);
    if (!data || (!context->avm1_data.request_ex && (!context->avm1_data.request || post)) ||
        url.type != FVM_VALUE_STRING || !size ||
        std::memchr(url.string, 0, size))
    {
        return FVM_OK;
    }
    FVM_Value &serial_value = data->properties["serial"];
    FVM_Value &received = data->properties["received"];
    FVM_Value &total = data->properties["total"];
    FVM_Value &loaded = target->properties["loaded"];
    const unsigned long serial = context->avm1_data.serial == serial_max ? 1 : context->avm1_data.serial + 1;
    context->avm1_data.serial = serial;
    FVM_Result result;
    if (context->avm1_data.request_ex)
    {
        FVM_AVM1DataRequestInfo get = {sizeof(get), url.string, size, FVM_AVM1_DATA_GET, 0, 0, 0, 0,
            get_flags | (target->resource_kind == FVM_RESOURCE_NET_STREAM ? FVM_AVM1_DATA_STREAM_BODY : 0U)};
        result = context->avm1_data.request_ex(context, target, post ? post : &get, serial, context->avm1_data.userdata);
    }
    else
    {
        result = context->avm1_data.request(context, target, url.string, size, serial, context->avm1_data.userdata);
    }
    if (result != FVM_OK)
    {
        return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
    }
    fvm_value_boolean(&loaded, 0);
    fvm_value_undefined(&total);
    fvm_value_number(&received, 0);
    fvm_value_number(&serial_value, serial);
    fvm_value_boolean(out, 1);
    return FVM_OK;
}
}


/* [GC:] EN: Release the admission pin when replacing or disabling the sink.
 * RU: Снять закрепление допуска при замене или отключении обработчика. */
static void release_rtmp_root(FVM_Context *context)
{
    if (context->avm1_data.rtmp_transport)
    {
        fvm_net::revoke_rtmp_sessions(context);
    }
    if (context->avm1_data.local_rtmp_root)
    {
        fvm_gc_unpin(context, context->avm1_data.local_rtmp_root);
        context->avm1_data.local_rtmp_root = 0;
    }
    fvm_detail::string().swap(context->avm1_data.rtmp_endpoint);
}


/* EN/RU: See flashvm/avm1_data.h. / См. flashvm/avm1_data.h. */
extern "C" FVM_Result fvm_avm1_set_data_request(FVM_Context *context, FVM_AVM1DataRequest request, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || (!request && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm1_data.request = request;
    context->avm1_data.request_ex = 0;
    context->avm1_data.userdata = userdata;
    release_rtmp_root(context);
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_data.h. / См. flashvm/avm1_data.h. */
extern "C" FVM_Result fvm_avm1_set_data_request_ex(FVM_Context *context, FVM_AVM1DataRequestEx request, void *userdata)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || (!request && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->avm1_data.request = 0;
    context->avm1_data.request_ex = request;
    context->avm1_data.userdata = userdata;
    release_rtmp_root(context);
    return FVM_OK;
}


/* [GC:] EN: Stage the grant before replacing the current transport binding.
 * RU: Подготовить разрешение до замены текущей привязки транспорта. */
static FVM_Result enable_rtmp(FVM_Context *context, FVM_Object *root, const char *endpoint)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        (root && (root->owner != context || root->resource_kind != FVM_RESOURCE_MOVIECLIP ||
         (!context->avm1_data.request_ex && !context->avm1_data.rtmp_transport))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::string next(endpoint ? endpoint : "");
        const FVM_Result result = root ? fvm_gc_pin(context, root) : FVM_OK;
        if (result == FVM_OK)
        {
            release_rtmp_root(context);
            context->avm1_data.local_rtmp_root = root;
            context->avm1_data.rtmp_endpoint.swap(next);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flashvm/avm1_data.h. / См. flashvm/avm1_data.h. */
extern "C" FVM_Result fvm_avm1_enable_local_rtmp(FVM_Context *context, FVM_Object *root)
{
    return enable_rtmp(context, root, 0);
}


/* EN/RU: See flashvm/avm1_data.h. / См. flashvm/avm1_data.h. */
extern "C" FVM_Result fvm_avm1_enable_rtmp_endpoint(FVM_Context *context, FVM_Object *root, const char *endpoint)
{
    FVM_RTMPAddress address;
    if (!context || !root || !endpoint || !fvm_rtmp_address(endpoint, std::strlen(endpoint), &address) ||
        ((address.tls || address.ipv6) && !context->avm1_data.rtmp_transport))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return enable_rtmp(context, root, endpoint);
}


/* [GC:] EN/RU: See flashvm/avm1_data.h. / См. flashvm/avm1_data.h. */
extern "C" FVM_Result fvm_avm1_data_update(FVM_Context *context, FVM_Object *target, unsigned long serial,
    unsigned int phase, const void *bytes, size_t size)
{
    const bool location = phase == FVM_AVM1_DATA_FINAL_URL || phase == FVM_AVM1_DATA_MEDIA_POLICY_URL;
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || !serial ||
        phase > FVM_AVM1_DATA_MEDIA_POLICY_URL ||
        (phase != FVM_AVM1_DATA_COMPLETE && phase != FVM_AVM1_DATA_CHUNK && !location && bytes) ||
        (location &&
         (!bytes || !size || size > FVM_SWF_IMPORT_LOCATION_MAX || std::memchr(bytes, 0, size))) ||
        (phase == FVM_AVM1_DATA_CHUNK && (!bytes || !size)) ||
        (phase == FVM_AVM1_DATA_COMPLETE && !bytes && size) ||
        (phase == FVM_AVM1_DATA_HTTP_STATUS && size && (size < http_status_min || size > FVM_AVM1_DATA_MAX_HTTP_STATUS)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *data = fvm_data::state(context, target);
        if (!data || (target->resource_kind == FVM_RESOURCE_LINKED_SOUND && context->movieclip_sound_busy))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const fvm_xml::Properties::iterator pending = data->properties.find("serial");
        if (pending == data->properties.end() || pending->second.type != FVM_VALUE_NUMBER ||
            pending->second.number != (double)serial)
        {
            return FVM_NOT_FOUND;
        }
        if (location)
        {
            const bool grant = phase == FVM_AVM1_DATA_MEDIA_POLICY_URL;
            if (target->resource_kind == FVM_RESOURCE_NET_STREAM)
            {
                return fvm_video_response(*target, static_cast<const char *>(bytes), size, grant);
            }
            if (grant)
            {
                return FVM_INVALID_ARGUMENT;
            }
            return target->resource_kind == FVM_RESOURCE_LINKED_SOUND ?
                fvm_avm2::set_sound_response_location(*target, static_cast<const char *>(bytes), size) : FVM_OK;
        }
        if (phase == FVM_AVM1_DATA_HTTP_STATUS)
        {
            if (target->resource_kind == FVM_RESOURCE_NET_REMOTING_BATCH)
            {
                return fvm_net::received_remoting(context, target, bytes, size, phase);
            }
            if (target->resource_kind == FVM_RESOURCE_NET_STREAM || target->resource_kind == FVM_RESOURCE_LINKED_SOUND ||
                (context->swf_loaded && context->swf_info.version < 8))
            {
                return FVM_OK;
            }
            const FVM_Value status = fvm_xml::number((double)size);
            return fvm_object_call_optional_args(context, target, "onHTTPStatus", 1, &status);
        }
        if (phase == FVM_AVM1_DATA_CHUNK)
        {
            if (target->resource_kind == FVM_RESOURCE_LINKED_SOUND)
            {
                return fvm_external_sound_chunk(context, target, bytes, size);
            }
            return target->resource_kind == FVM_RESOURCE_NET_STREAM ?
                fvm_net::received(context, target, bytes, size, phase) : FVM_INVALID_ARGUMENT;
        }
        data->properties["received"] = fvm_xml::number((double)size);
        if (phase == FVM_AVM1_DATA_PROGRESS)
        {
            return FVM_OK;
        }
        if (target->resource_kind == FVM_RESOURCE_NET_STREAM)
        {
            pending->second = fvm_xml::number(0);
            return fvm_net::received(context, target, bytes, size, phase);
        }
        if (target->resource_kind == FVM_RESOURCE_NET_REMOTING_BATCH)
        {
            pending->second = fvm_xml::number(0);
            return fvm_net::received_remoting(context, target, bytes, size, phase);
        }
        if (target->resource_kind == FVM_RESOURCE_LINKED_SOUND)
        {
            pending->second = fvm_xml::number(0);
            return fvm_external_sound_received(context, target, bytes, size, phase == FVM_AVM1_DATA_COMPLETE);
        }
        FVM_Value input;
        fvm_value_undefined(&input);
        bool success = phase == FVM_AVM1_DATA_COMPLETE && size <= FVM_DATA_MAX_BYTES;
        if (success)
        {
            const FVM_Result made = fvm_value_string_bytes(&input, bytes ? static_cast<const char *>(bytes) : "", size);
            success = made == FVM_OK && fvm_validate_value(context, &input) == FVM_OK;
        }
        if (success)
        {
            data->properties["total"] = fvm_xml::number((double)size);
        }
        else
        {
            fvm_value_undefined(&input);
        }
        fvm_value_boolean(&target->properties["loaded"], success);
        pending->second = fvm_xml::number(0);
        const FVM_Result delivered = fvm_object_call_optional_args(context, target, "onData", 1, &input);
        return delivered == FVM_OK ? fvm_stage_request_update(context) : delivered;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}


/* EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
unsigned long fvm_data_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].callback == callback)
        {
            return bindings[i].id;
        }
    }
    return callback == send_xml ? send_xml_id : fvm_loadvars_callback_id(callback);
}


/* EN/RU: See data_internal.hpp. / См. data_internal.hpp. */
FVM_NativeFunction fvm_data_callback_from_id(unsigned long id)
{
    for (size_t i = 0; i < sizeof(bindings) / sizeof(bindings[0]); ++i)
    {
        if (bindings[i].id == id)
        {
            return bindings[i].callback;
        }
    }
    return id == send_xml_id ? send_xml : fvm_loadvars_callback_from_id(id);
}
