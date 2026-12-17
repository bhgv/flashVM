/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose selected Player 9 contracts over the shared VM-side service instances.
 * RU: Подключить контракты Player 9 к общим объектам служб виртуальной машины.
 */
#include "socket.hpp"
#include "amf_contracts.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_connections.hpp"
#include "library_net_options.hpp"
#include "graphics.hpp"
#include "library_scene_values.hpp"
#include "library_services.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "loader_security.hpp"
#include "../standard/connection/connections.hpp"
#include "../standard/xml/xml_internal.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/function.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char ServiceKey[] = "__avm2_legacy_service"; /* Non-enumerable identity of a wrapped VM object. */


/* EN: The exact AS3 spelling with argument and assignment policies.
 * RU: Точное имя AS3 и ограничения числа аргументов и записи. */
struct Member
{
    GlobalNative id; /* Declaring class. */
    const char *name; /* Public name in AS3. */
    bool static_member; /* Select the class instead of an instance. */
    bool method; /* Value false denotes a property. */
    Type write_type; /* AnyType denotes a read-only property. */
    unsigned int minimum; /* Required operands. */
    unsigned int maximum; /* Maximum operands, 255 for rest arguments. */
};

#define READ(id, name) {id, name, false, false, AnyType, 0, 0}
#define SREAD(id, name) {id, name, true, false, AnyType, 0, 0}
#define FIELD(id, name, type) {id, name, false, false, type, 0, 0}
#define METHOD(id, name, min, max) {id, name, false, true, AnyType, min, max}
#define STATIC(id, name, min, max) {id, name, true, true, AnyType, min, max}
#include "library_legacy_members.inc"
#undef STATIC
#undef METHOD
#undef FIELD
#undef SREAD
#undef READ


/* EN: Match an allowed member without consulting guest-defined properties.
 * RU: Найти разрешённый член без обращения к свойствам кода гостя. */
const Member *find_member(GlobalNative id, bool static_member, const FVM_Value &name)
{
    for (const Member *entry = LegacyMembers; entry->name; ++entry)
    {
        if ((entry->id == id || (id == NativeXmlDocument && entry->id == NativeXmlNode)) &&
            entry->static_member == static_member && core_name(name, entry->name))
        {
            return entry;
        }
    }
    return 0;
}


/* [GC:] EN: Borrow the installed standard class for one guarded callback.
 * RU: Заимствовать стандартный класс для одного защищённого вызова. */
FVM_Object *legacy_class(FVM_Context *context, GlobalNative id)
{
    FVM_Object *container = context->global;
    const char *qualified = library_class_name(id);
    const char *short_name = std::strchr(qualified, ':') + 2;
    if (id == NativeSecurity)
    {
        container = fvm_xml::edge(container, "System");
        short_name = "security";
    }
    if (id == NativeFileReference || id == NativeFileReferenceList || id == NativeExternalInterface)
    {
        container = fvm_xml::edge(fvm_xml::edge(container, "flash"), id == NativeExternalInterface ? "external" : "net");
    }
    if (id == NativeXmlDocument)
    {
        short_name = "XML";
    }
    return fvm_xml::edge(container, short_name);
}


/* [GC:] EN: Retain a class identity on a shared-service instance without changing its native storage.
 * RU: Сохранить идентичность класса на объекте службы без замены её нативного состояния. */
void mark_legacy(FVM_Object &value, GlobalNative id)
{
    if (id >= NativeFileReference && id <= NativeMicrophone)
    {
        value.properties[ServiceKey] = number(id);
        value.attributes[ServiceKey] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
}


/* EN: Select the live source sandbox without granting any new host permissions.
 * RU: Определить песочницу источника без предоставления новых прав. */
FVM_Result security_property(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "disableAVM1Loading"))
    {
        fvm_value_boolean(&out, avm1_loading_disabled(context));
        return FVM_OK;
    }
    if (core_name(name, "sandboxType"))
    {
        return fvm_value_string(&out, fvm_connections::origin(context).remote ? "remote" : "localWithFile");
    }
    const char *const keys[] = {"REMOTE", "LOCAL_WITH_FILE", "LOCAL_WITH_NETWORK", "LOCAL_TRUSTED"};
    const char *const values[] = {"remote", "localWithFile", "localWithNetwork", "localTrusted"};
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        if (core_name(name, keys[i]))
        {
            return fvm_value_string(&out, values[i]);
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Return the service-specific setter name, if the shared implementation uses a method.
 * RU: Вернуть имя обработчика записи, если общая реализация использует метод. */
const char *setter(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeNetStream && core_name(name, "bufferTime"))
    {
        return "setBufferTime";
    }
    if (id == NativeMicrophone)
    {
        return core_name(name, "gain") ? "setGain" : "setRate";
    }
    return 0;
}
}


/* EN/RU: See library_services.hpp. / См. library_services.hpp. */
bool service_class(GlobalNative id)
{
    return (id >= NativeXmlNode && id <= NativeObjectOutput) || id == NativeSocket;
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
GlobalNative service_value_id(FVM_Context *context, FVM_Object *value)
{
    if (value->resource_kind == FVM_RESOURCE_MOVIECLIP)
    {
        const GlobalNative role = display_role(value);
        return role == NativeMorphShape || role == NativeAVM1Movie || role == NativeStaticText ||
            role == NativeVideo ? role : NoNative;
    }
    const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator xml = value->attributes.find("$xmlState");
    if (xml != value->attributes.end() && (xml->second & FVM_PROPERTY_READ_ONLY))
    {
        if (FVM_Object *data = fvm_xml::state(context, value))
        {
            return fvm_xml::kind(data) == FVM_XML_DOCUMENT ? NativeXmlDocument : NativeXmlNode;
        }
    }
    const Properties::const_iterator mark = value->properties.find(ServiceKey);
    const fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = value->attributes.find(ServiceKey);
    return mark == value->properties.end() || flags == value->attributes.end() ||
        !(flags->second & FVM_PROPERTY_READ_ONLY) || mark->second.type != FVM_VALUE_NUMBER ||
        !(mark->second.number >= NativeFileReference && mark->second.number <= NativeMicrophone) ?
        NoNative : static_cast<GlobalNative>(mark->second.number);
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result read_service_member(FVM_Context *context, const FVM_Value &receiver, GlobalNative id, GlobalNative klass,
                               const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeSocket)
    {
        return read_socket(*receiver.object, name, out);
    }
    if (id == NativeCamera || id == NativeXmlSocket || id == NativeNetStream || id == NativeLocalConnection ||
        id == NativeNetConnection || id == NativeSharedObject)
    {
        const FVM_Result result = read_connection_field(*receiver.object, id, name, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    if (id == NativeNetConnection || klass == NativeNetConnection || id == NativeNetStream)
    {
        const FVM_Result result = read_net_option(*receiver.object, id, klass, name, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    if ((klass == NativeSharedObject && core_name(name, "defaultObjectEncoding")) ||
        (id == NativeSharedObject && core_name(name, "objectEncoding")))
    {
        return read_shared_encoding(*receiver.object, id == NoNative, out);
    }
    if (id == NativeObjectInput || id == NativeObjectOutput)
    {
        return read_amf_stream(*receiver.object, id, name, out);
    }
    if (klass == NativeSecurity)
    {
        const FVM_Result result = security_property(context, name, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    const Member *member = find_member(id == NoNative ? klass : id, id == NoNative, name);
    if (!member || member->method)
    {
        if (id >= NativeVideo && id <= NativeTextSnapshot)
        {
            return read_scene_value(receiver, id, name, out);
        }
        return read_service_data(context, receiver, id == NoNative ? klass : id, name, out);
    }
    FVM_Object *source = id == NoNative ? legacy_class(context, klass) : receiver.object;
    if (!source)
    {
        return FVM_UNSUPPORTED;
    }
    if (id == NativeLocalConnection || id == NativeSharedObject)
    {
        if (id == NativeSharedObject && core_name(name, "size"))
        {
            return read_shared_size(*source, out);
        }
        if (core_name(name, "domain") || core_name(name, "size"))
        {
            return fvm_object_call(context, source, id == NativeLocalConnection ? "domain" : "getSize", 0, 0, &out);
        }
    }
    const FVM_Result result = fvm_object_get(context, source, legacy_service_name(id, member->name), &out);
    if (result == FVM_OK && id == NativeNetConnection && out.type == FVM_VALUE_NULL && core_name(name, "uri"))
    {
        /* EN: AS3 exposes the admitted local endpoint as a counted string.
         * RU: AS3 выдаёт открытый локальный адрес как строку известной длины. */
        FVM_Value connected;
        const FVM_Result state = fvm_object_get(context, source, "connected", &connected);
        if (state != FVM_OK)
        {
            return state;
        }
        if (connected.type == FVM_VALUE_BOOLEAN && connected.boolean)
        {
            return fvm_value_string(&out, "null");
        }
    }
    if (result == FVM_OK && id == NativeXmlDocument && out.type == FVM_VALUE_UNDEFINED &&
        (core_name(name, "xmlDecl") || core_name(name, "docTypeDecl")))
    {
        /* EN: AS3 declaration slots default to null. RU: Слоты объявлений AS3 по умолчанию равны null. */
        out = object(0);
    }
    if (result == FVM_OK && out.type == FVM_VALUE_OBJECT &&
        (core_name(name, "attributes") || core_name(name, "idMap")) &&
        out.object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT)
    {
        out.object->resource_kind = FVM_RESOURCE_OBJECT;
    }
    if (result == FVM_OK && id == NativeFileReferenceList && out.type == FVM_VALUE_OBJECT)
    {
        for (fvm_xml::Slots::const_iterator it = out.object->indexed.begin(); it != out.object->indexed.end(); ++it)
        {
            if (it->second.type == FVM_VALUE_OBJECT && it->second.object)
            {
                mark_legacy(*it->second.object, NativeFileReference);
            }
        }
    }
    return result;
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result write_service_member(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
                                const FVM_Value &name, const FVM_Value &value)
{
    if (id == NativeSecurity && core_name(name, "disableAVM1Loading"))
    {
        FVM_Value flag = value;
        const FVM_Result result = coerce(context, flag, BooleanType);
        if (result == FVM_OK)
        {
            context->global->properties[FVM_AVM2_DISABLE_AVM1_KEY] = flag;
        }
        return result;
    }
    if (id == NativeSocket)
    {
        return write_socket(*receiver.object, name, value);
    }
    if ((id == NativeLocalConnection || id == NativeNetStream || id == NativeNetConnection || id == NativeSharedObject) &&
        builtin_class_id(context, receiver) == NoNative && core_name(name, "client"))
    {
        return set_connection_client(*receiver.object, value);
    }
    if (id == NativeNetConnection || id == NativeNetStream)
    {
        const FVM_Result result = write_net_option(*receiver.object, id, name, value);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
    }
    if (id == NativeSharedObject)
    {
        const bool class_default = builtin_class_id(context, receiver) == NativeSharedObject;
        if (!class_default && core_name(name, "fps"))
        {
            return write_shared_fps(*receiver.object, value);
        }
        if (core_name(name, class_default ? "defaultObjectEncoding" : "objectEncoding"))
        {
            return write_shared_encoding(*receiver.object, class_default, value);
        }
    }
    const Member *member = find_member(id, false, name);
    if (!member)
    {
        if (id >= NativeVideo && id <= NativeTextSnapshot)
        {
            const FVM_Result result = write_scene_value(receiver, id, name, value);
            FVM_Value ignored;
            return result == FVM_NOT_FOUND && read_scene_value(receiver, id, name, ignored) == FVM_OK ?
                raise_error(context, NativeReferenceError, "Read-only scene value", FVM_AVM2_READ_ONLY_ERROR) : result;
        }
        return write_service_data(context, receiver, id, name, value);
    }
    if (member->method || member->write_type == AnyType)
    {
        return raise_error(context, NativeReferenceError, "Read-only service member", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value typed = value;
    const FVM_Result result = coerce(context, typed, member->write_type);
    if (result != FVM_OK)
    {
        return result;
    }
    const char *target = setter(id, name);
    FVM_Value ignored;
    return target ? fvm_object_call(context, receiver.object, target, 1, &typed, &ignored) :
        fvm_object_set(context, receiver.object, member->name, &typed);
}


/* EN/RU: See library_services.hpp. / См. library_services.hpp. */
size_t service_method_arity(FVM_Context *context, const FVM_Value &receiver, GlobalNative id, GlobalNative klass,
                            const FVM_Value &name)
{
    const GlobalNative selected = id == NoNative ? klass : id;
    if (id == NativeSocket)
    {
        return socket_arity(name);
    }
    if (id == NativeObjectInput || id == NativeObjectOutput)
    {
        return amf_stream_arity(id, name);
    }
    if (id == NativeDynamicPropertyOutput && core_name(name, "writeDynamicProperty"))
    {
        return 2;
    }
    const Member *member = find_member(selected, id == NoNative, name);
    if (selected >= NativeVideo && selected <= NativeTextSnapshot && id == selected)
    {
        return scene_value_arity(selected, name);
    }
    return member && member->method ? member->minimum : service_data_arity(context, receiver, selected, name);
}


/* [GC:] EN: Share the standard constructor on the owner thread.
 * RU: Вызвать общий конструктор в потоке владельца. */
FVM_Result ServiceOperation::legacy_construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t minimum = id == NativeXmlNode ? 2 : id == NativeNetStream ? 1 : 0;
    const size_t maximum = id == NativeXmlDocument ? 1 : id == NativeXmlSocket ? 2 : minimum;
    if (count < minimum || count > maximum)
    {
        return raise_error(context, NativeArgumentError, "Invalid constructor arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Object *klass = legacy_class(context, id);
    if (!klass || !klass->constructable.callback)
    {
        return raise_error(context, NativeArgumentError, "Service cannot be constructed", 1112);
    }
    FVM_Object *instance = 0;
    const FVM_Result result = fvm_function_construct(context, klass, id == NativeXmlSocket ? 0 : count, args, &instance);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, instance);
    mark_legacy(*instance, id);
    if (id == NativeNetConnection)
    {
        initialize_net_encoding(*instance);
    }
    out = object(instance);
    if (id == NativeXmlSocket && count == 2 && args[0].type != FVM_VALUE_NULL)
    {
        FVM_Value ignored;
        return fvm_object_call(context, instance, "connect", 2, args, &ignored);
    }
    return FVM_OK;
}


/* [GC:] EN: Invoke a bridged callback with AS3 return and argument conventions.
 * RU: Вызвать общий обработчик с правилами аргументов и результата AS3. */
FVM_Result ServiceOperation::legacy_call(const FVM_Value &receiver, GlobalNative id, bool is_static,
                                         const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const Member *member = find_member(id, is_static, name);
    if (!member || !member->method)
    {
        return FVM_NOT_FOUND;
    }
    if (count < member->minimum || count > member->maximum)
    {
        return raise_error(context, NativeArgumentError, "Invalid service method arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeAVM1Movie)
    {
        /* Player 9 checks its optional AVM1 interoperability capability before dispatch.
         * Player 9 проверяет доступность особого режима AVM1 до вызова. */
        const unsigned int unavailable = 2014; /* Feature is unavailable for this movie. */
        return raise_error(context, NativeIllegalOperationError, "AVM1Movie interoperability is unavailable", unavailable);
    }
    FVM_Object *target = is_static ? legacy_class(context, id) : receiver.object;
    if (!target)
    {
        return FVM_UNSUPPORTED;
    }
    const char *method = legacy_service_name(id, member->name);
    FVM_Value adjusted;
    if (id == NativeNetStream && (core_name(name, "pause") || core_name(name, "resume") || core_name(name, "togglePause")))
    {
        method = "pause";
        fvm_value_boolean(&adjusted, core_name(name, "pause"));
        args = &adjusted;
        count = core_name(name, "togglePause") ? 0 : 1;
    }
    const FVM_Result result = invoke_legacy(*target, receiver, id, is_static, name, method, count, args, out);
    if (result == FVM_OK && is_static && out.type == FVM_VALUE_OBJECT && out.object &&
        (id == NativeCamera || id == NativeMicrophone || id == NativeSharedObject))
    {
        mark_legacy(*out.object, id);
    }
    if (result == FVM_OK && id == NativeSharedObject && core_name(name, "flush") &&
        out.type == FVM_VALUE_BOOLEAN)
    {
        if (!out.boolean)
        {
            return raise_error(context, NativeError, "SharedObject persistence is unavailable", 2130);
        }
        return fvm_value_string(&out, "flushed");
    }
    return result;
}


/* [GC:] EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Result ServiceOperation::call(const FVM_Value &receiver, GlobalNative id, GlobalNative klass, const FVM_Value &name,
                                   size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (id == NativeSocket)
    {
        return SocketOperation(frame_).call(*receiver.object, name, count, args, out);
    }
    if (id == NativeVideo)
    {
        return call_video(*receiver.object, name, count, args, out);
    }
    if (id == NativeObjectInput || id == NativeObjectOutput)
    {
        return call_amf_stream(frame_, *receiver.object, id, name, count, args, out);
    }
    if (id == NativeDynamicPropertyOutput && core_name(name, "writeDynamicProperty"))
    {
        return add_amf_property(frame_, *receiver.object, count, args, out);
    }
    if (id == NativeTextSnapshot)
    {
        return call_text_snapshot(*receiver.object, name, count, args, frame_.script_.work, out);
    }
    const GlobalNative selected = id == NoNative ? klass : id;
    const FVM_Result result = legacy_call(receiver, selected, id == NoNative, name, count, args, out);
    return result == FVM_NOT_FOUND ? data_call(receiver, selected, name, count, args, out) : result;
}
}
