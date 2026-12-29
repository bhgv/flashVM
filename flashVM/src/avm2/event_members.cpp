/* Copyright (c) 2026 bhgv
 * EN: Verify and resolve the native signatures inherited by authored event instances.
 * RU: Проверять и разрешать нативные сигнатуры, наследуемые авторскими событиями.
 */
#include "event_members.hpp"
#include "air_permissions.hpp"
#include "abc_ids.h"
#include "events.hpp"
#include "game_input.hpp"
#include "audio_output.hpp"
#include "input_events.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "prepare.hpp"
#include "reader.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const EventMethodInfo Methods[] = {
    {"addEventListener", 2, 5, VoidType, {StringType, FunctionType, BooleanType, IntType, BooleanType}, false},
    {"removeEventListener", 2, 3, VoidType, {StringType, FunctionType, BooleanType}, false},
    {"hasEventListener", 1, 1, BooleanType, {StringType}, false},
    {"willTrigger", 1, 1, BooleanType, {StringType}, false},
    {"dispatchEvent", 1, 1, BooleanType, {EventType}, false},
    {"stopPropagation", 0, 0, VoidType, {AnyType}, false},
    {"stopImmediatePropagation", 0, 0, VoidType, {AnyType}, false},
    {"preventDefault", 0, 0, VoidType, {AnyType}, false},
    {"isDefaultPrevented", 0, 0, BooleanType, {AnyType}, false},
    {"clone", 0, 0, EventType, {AnyType}, false},
    {"updateAfterEvent", 0, 0, VoidType, {AnyType}, false},
    {"toString", 0, 0, StringType, {AnyType}, false},
    {"formatToString", 1, 1, StringType, {StringType}, true}
}; /* Indexed by the EventMethod enum. */


/* EN: Read a native field's return and assignment type. Only native event
 * constructors carry these fields. writable is defined for a matching field.
 * RU: Получить тип чтения и записи нативного поля. Поля принадлежат классам
 * с нативным конструктором события. writable установлен для найденного поля. */
Type event_field_type(GlobalNative id, const FVM_Value &name, bool &writable)
{
    writable = false;
    if (id == NativeEventDispatcher || !event_constructor(id))
    {
        return AnyType;
    }
    if (load_name(name, "type"))
    {
        return StringType;
    }
    if (load_name(name, "bubbles") || load_name(name, "cancelable"))
    {
        return BooleanType;
    }
    if (load_name(name, "target") || load_name(name, "currentTarget"))
    {
        return ObjectType;
    }
    if (load_name(name, "eventPhase"))
    {
        return UIntType;
    }
    return payload_event_class(id) ? payload_event_field_type(id, name, writable) :
        input_event_field_type(id, name, writable);
}


/* EN: Check the borrowed authored signature against one native function or accessor.
 * RU: Сверить заимствованную авторскую сигнатуру с нативной функцией или аксессором. */
FVM_Result verify_signature(Linker &linker, const ClassMember &binding, const EventMethodInfo &native)
{
    const Method &method = linker.movie.methods[binding.target];
    const Block &block = *linker.blocks[linker.movie.entries[method.entry].block];
    const FVM_ABCMethod &signature = block.signatures[binding.target - block.base];
    if (signature.parameters != native.parameters || signature.optional != native.parameters - native.minimum ||
        ((signature.flags & FVM_ABC_METHOD_REST) != 0) != native.rest)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader parameters(block.source.data, block.source.size, signature.parameter_types);
    unsigned long name = signature.return_type;
    for (size_t i = 0; i <= native.parameters; ++i)
    {
        if (i && !parameters.number(name))
        {
            return FVM_INVALID_ARGUMENT;
        }
        Type type;
        size_t klass;
        const FVM_Result status = resolve_type(linker, block, name, type, klass);
        if (status != FVM_OK || type != (i ? native.arguments[i - 1] : native.result))
        {
            return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See event_members.hpp. / См. event_members.hpp. */
const EventMethodInfo &event_method_info(EventMethod method)
{
    return Methods[method];
}


/* EN/RU: See event_members.hpp. / См. event_members.hpp. */
EventMethod native_event_method(GlobalNative id, const FVM_Value &name)
{
    const bool dispatcher = id == NativeEventDispatcher;
    if (dispatcher && load_name(name, Methods[Format].name))
    {
        return Format;
    }
    if (!dispatcher && !event_constructor(id))
    {
        return UnknownMethod;
    }
    const bool redraw = id == NativeMouseEvent || id == NativeKeyboardEvent || id == NativeFocusEvent ||
        id == NativeTimerEvent || id == NativeTouchEvent || gesture_event_class(id);
    for (unsigned int i = dispatcher ? Listen : Stop; i < (dispatcher ? Stop : UnknownMethod); ++i)
    {
        if ((i != Redraw || redraw) && load_name(name, Methods[i].name))
        {
            return static_cast<EventMethod>(i);
        }
    }
    return UnknownMethod;
}


/* EN/RU: See event_members.hpp. / См. event_members.hpp. */
bool event_native_member(GlobalNative id, const FVM_Value &name)
{
    bool writable = false;
    return native_event_method(id, name) != UnknownMethod || event_field_type(id, name, writable) != AnyType;
}


/* EN/RU: See event_members.hpp. / См. event_members.hpp. */
GlobalNative event_native_receiver(FVM_Context *context, const FVM_Value &receiver)
{
    if (loader_instance(context, EventType, receiver))
    {
        const FVM_Value id = load_slot(receiver.object, EventClass);
        if (id.type == FVM_VALUE_NUMBER)
        {
            return (id.number == NativeGameInputEvent && !game_input_admitted(context)) ||
                (id.number == NativeAudioOutputChangeEvent && !audio_output_admitted(context)) ||
                (id.number == NativePermissionEvent && !air_permissions_admitted(context)) ?
                NativeEvent : static_cast<GlobalNative>(id.number);
        }
        const GlobalNative payload = payload_event_id(*receiver.object);
        return payload == NoNative ? NativeEvent : payload;
    }
    return loader_instance(context, EventDispatcherType, receiver) ? NativeEventDispatcher : NoNative;
}


/* EN/RU: See event_members.hpp. / См. event_members.hpp. */
FVM_Result check_event_override(Linker &linker, GlobalNative id, const TraitKey &key, const ClassMember &member)
{
    if (key.space != linker.movie.public_namespace)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Value name;
    fvm_value_string_bytes(&name, key.text, key.length);
    const EventMethod method = native_event_method(id, name);
    bool writable = false;
    const Type field = method == UnknownMethod ? event_field_type(id, name, writable) : AnyType;
    if (method == UnknownMethod && field == AnyType)
    {
        return FVM_NOT_FOUND;
    }
    const bool native_slot = (id == NativeAsyncErrorEvent && load_name(name, "error")) ||
        (id == NativeNetFilterEvent && (load_name(name, "header") || load_name(name, "data")));
    if (native_slot || !(member.flags & FVM_ABC_TRAIT_OVERRIDE))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (method != UnknownMethod)
    {
        return member.binding == MethodBinding ? verify_signature(linker, member, Methods[method]) : FVM_INVALID_ARGUMENT;
    }
    const bool setter = member.binding == SetterBinding;
    if (member.binding != GetterBinding && !(setter && writable))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const EventMethodInfo accessor = {0, setter ? 1U : 0U, setter ? 1U : 0U,
        setter ? VoidType : field, {field}, false};
    return verify_signature(linker, member, accessor);
}
}
