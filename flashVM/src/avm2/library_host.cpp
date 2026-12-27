/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind Player 9 keyboard, cursor, platform and URL services to the owner context.
 * RU: Связать клавиатуру, курсор, параметры платформы и службу URL Player 9 с владельцем.
 */
#include "player9_services.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_host.hpp"
#include "library_gc_hint.hpp"
#include "library_cursor.hpp"
#include "library_cursor_data.hpp"
#include "input_events.hpp"
#include "flashvm/gesture_event.h"
#include "library_services.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/sampler_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/avm1.h"
#include "flashvm/gc.h"
#include "flashvm/keyboard.h"
#include "flashvm/mouse.h"
#include "flashvm/touch.h"
#include "flashvm/property.h"
#include <limits>

extern "C" FVM_Result fvm_exec_url(FVM_Context *, const FVM_Value *, const FVM_Value *, unsigned int);

namespace fvm_avm2
{
namespace
{
const char CommandPrefix[] = "FSCommand:"; /* Host URL sink's existing command protocol. */
const char ImeInstance[] = "_avm2_ime_instance"; /* Managed event dispatcher shared by the owner's movies. */
}


/* [GC:] EN/RU: See library_host.hpp. / См. library_host.hpp. */
FVM_Object *ime_dispatcher(FVM_Context *context)
{
    FVM_Value ime;
    return fvm_movieclip_storage::field(context->global, ImeInstance, ime) == FVM_OK &&
        library_value_id(context, ime) == NativeIME ? ime.object : 0;
}


namespace
{


/* EN: Public key name and exact Player 9 virtual-key code.
 * RU: Открытое имя клавиши и точный виртуальный код Player 9. */
struct KeyCode
{
    const char *name;  /* Exact AS3 static constant. */
    unsigned int code; /* Player virtual key. */
};

const KeyCode Keys[] = {
#include "keyboard_constants.inc"
};


/* EN: Read keyboard constants and the owner's actual lock toggles.
 * RU: Прочитать константы клавиатуры и действительные состояния фиксаторов. */
FVM_Result keyboard(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "capsLock") || core_name(name, "numLock"))
    {
        FVM_KeyboardState state;
        state.struct_size = sizeof(state);
        const FVM_Result result = fvm_input_get_keyboard(context, &state);
        if (result == FVM_OK)
        {
            fvm_value_boolean(&out, core_name(name, "capsLock") ? state.caps_lock : state.num_lock);
        }
        return result;
    }
    for (size_t i = 0; i < sizeof(Keys) / sizeof(*Keys); ++i)
    {
        if (core_name(name, Keys[i].name))
        {
            fvm_value_number(&out, Keys[i].code);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Report known per-owner memory and encoding preference.
 * RU: Вернуть известный объём памяти владельца и выбранную кодировку. */
FVM_Result system(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "ime"))
    {
        using namespace fvm_movieclip_storage;
        if (FVM_Object *ime = ime_dispatcher(context))
        {
            out = object(ime);
            return FVM_OK;
        }
        const FVM_Result result = new_library_value(context, NativeIME, out);
        if (result == FVM_OK)
        {
            context->global->properties[ImeInstance] = out;
            context->global->attributes[ImeInstance] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        }
        return result;
    }
    if (core_name(name, "useCodePage"))
    {
        fvm_value_boolean(&out, context->avm2_use_code_page);
        return FVM_OK;
    }
    if (core_name(name, "vmVersion"))
    {
        return fvm_value_string(&out, "FlashVM AVM2");
    }
    if (core_name(name, "totalMemory"))
    {
        const double bytes = static_cast<double>(context->objects.size()) * sizeof(FVM_Object);
        fvm_value_number(&out, bytes < 4294967295.0 ? bytes : 4294967295.0);
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}
}


/* EN: String constants and the corresponding portable request.
 * RU: Строковые константы и соответствующий переносимый запрос. */
namespace
{
struct TouchModeEntry
{
    FVM_MultitouchMode mode;
    const char *constant;
    const char *value;
};

const TouchModeEntry TouchModes[] = {
    {FVM_MULTITOUCH_MODE_NONE, "NONE", "none"},
    {FVM_MULTITOUCH_MODE_GESTURE, "GESTURE", "gesture"},
    {FVM_MULTITOUCH_MODE_TOUCH_POINT, "TOUCH_POINT", "touchPoint"}
};


/* EN: Report only host-declared touch support, not inferred hardware.
 * RU: Сообщать только заявленную хостом поддержку, не угадывать оборудование. */
FVM_Result read_multitouch(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "inputMode"))
    {
        FVM_MultitouchMode mode;
        const FVM_Result result = fvm_input_get_multitouch_mode(context, &mode);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < sizeof(TouchModes) / sizeof(*TouchModes); ++i)
        {
            if (TouchModes[i].mode == mode)
            {
                return fvm_value_string(&out, TouchModes[i].value);
            }
        }
        return FVM_ERROR;
    }
    if (core_name(name, "supportsTouchEvents") || core_name(name, "maxTouchPoints"))
    {
        unsigned long count = 0;
        const FVM_Result result = fvm_input_get_max_touch_points(context, &count);
        if (result == FVM_OK)
        {
            if (core_name(name, "maxTouchPoints"))
            {
                fvm_value_number(&out, static_cast<double>(count));
            }
            else
            {
                fvm_value_boolean(&out, count != 0);
            }
        }
        return result;
    }
    if (core_name(name, "supportsGestureEvents") || core_name(name, "supportedGestures"))
    {
        unsigned long mask = 0;
        const FVM_Result result = fvm_input_get_gesture_event_mask(context, &mask);
        if (result != FVM_OK)
        {
            return result;
        }
        if (core_name(name, "supportsGestureEvents"))
        {
            fvm_value_boolean(&out, mask != 0);
            return FVM_OK;
        }
        return gesture_capability_vector(context, mask, out);
    }
    return FVM_NOT_FOUND;
}
}


/* [GC:] EN/RU: See library_host.hpp. / См. library_host.hpp. */
FVM_Result write_multitouch_mode(FVM_Context *context, const FVM_Value &value)
{
    FVM_Value mode = value;
    const FVM_Result result = coerce(context, mode, StringType);
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = 0; i < sizeof(TouchModes) / sizeof(*TouchModes); ++i)
    {
        if (core_name(mode, TouchModes[i].value))
        {
            return fvm_input_set_multitouch_mode(context, TouchModes[i].mode);
        }
    }
    return raise_error(context, NativeArgumentError, "Invalid Multitouch.inputMode", 2008);
}


/* EN/RU: See library_host.hpp. / См. library_host.hpp. */
FVM_Result read_host_member(FVM_Context *context, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    switch (id)
    {
    case NativeMouse:
    case NativeMouseCursor:
        return read_cursor_member(context, id, name, out);
    case NativeKeyboard:
        return keyboard(context, name, out);
    case NativeMultitouch:
        return read_multitouch(context, name, out);
    case NativeMultitouchInputMode:
        for (size_t i = 0; i < sizeof(TouchModes) / sizeof(*TouchModes); ++i)
        {
            if (core_name(name, TouchModes[i].constant))
            {
                return fvm_value_string(&out, TouchModes[i].value);
            }
        }
        break;
    case NativeCapabilities:
        return read_capabilities(context, name, out);
    case NativeSystem:
        return system(context, name, out);
    case NativeAccessibility:
        if (core_name(name, "active"))
        {
            fvm_value_boolean(&out, 0);
            return FVM_OK;
        }
        break;
    default:
        break;
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See library_host.hpp. / См. library_host.hpp. */
size_t host_method_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeError)
    {
        return core_name(name, "getErrorMessage") ? 1 :
            core_name(name, "throwError") ? 2 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeMouse)
    {
        const size_t cursor = cursor_registration_arity(name);
        if (cursor != FVM_AVM2_NO_METHOD)
        {
            return cursor;
        }
    }
    if ((id == NativeKeyboard && core_name(name, "isAccessible")) ||
        (id == NativeMouse && (core_name(name, "show") || core_name(name, "hide"))) ||
        (id == NativeSystem && (core_name(name, "gc") || core_name(name, "pause") || core_name(name, "resume"))) ||
        (id == NativeAccessibility && core_name(name, "updateProperties")))
    {
        return 0;
    }
    if (id == NativeSystem && (core_name(name, "exit") || core_name(name, "setClipboard")))
    {
        return 1;
    }
    if (id == NativeFSCommand && core_name(name, "_fscommand"))
    {
        return 2;
    }
    if (id == NativeAccessibility && core_name(name, "sendEvent"))
    {
        return 4;
    }
    return FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::host(GlobalNative id, const FVM_Value &name, size_t count,
                                  const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id == NativeFSCommand)
    {
        return global(NativeFscommand, count, args, out);
    }
    if (id == NativeMouse && cursor_registration_arity(name) != FVM_AVM2_NO_METHOD)
    {
        return call_cursor_registration(context, name, count, args, out);
    }
    if (system_gc_hint_trait(id, name))
    {
        return system_gc_hint(count, args, out);
    }
    const size_t arity = host_method_arity(id, name);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (id == NativeError)
    {
        return error_method(arity == 2, count, args, out);
    }
    if (count != arity && !(id == NativeAccessibility && arity == 4 && count == 3))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of host method arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeAccessibility)
    {
        if (arity == 4)
        {
            const Type types[] = {DisplayObjectType, UIntType, UIntType, BooleanType};
            for (size_t i = 0; i < count; ++i)
            {
                FVM_Value argument = args[i];
                const FVM_Result result = frame_.coerce_operand(argument, types[i], FVM_AVM2_NO_CLASS);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
        const unsigned int unavailable = 2014; /* No accessibility provider in this profile. */
        return raise_error(context, NativeError, "Feature is not available at this time.", unavailable);
    }
    fvm_value_undefined(&out);
    if (id == NativeKeyboard)
    {
        fvm_value_boolean(&out, 1);
    }
    else if (id == NativeMouse)
    {
        int previous = 0;
        return fvm_input_set_cursor_visible(context, core_name(name, "show") ? 1 : 0, &previous);
    }
    else if (id == NativeSystem)
    {
        return system_method(name, args, out);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::global(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (id >= NativeHeapDump && id <= NativeMMEndCommand)
    {
        return Player9Operation(frame_).global(id, count, args, out);
    }
    if (id >= NativeRegisterClassAlias)
    {
        return ServiceOperation(frame_).global(id, count, args, out);
    }
    if (id >= NativeClearSamples && id <= NativeSamplerInvocationCount)
    {
        const size_t maximum = library_function_arity(id);
        const size_t minimum = id == NativeGetMemberNames ? 1 : maximum;
        if (count < minimum || count > maximum)
        {
            return raise_error(context, NativeArgumentError, "Wrong number of sampler arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        return sampler(id, count, args, out);
    }
    if (!count || count > 2)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of URL service arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    fvm_value_string(&values[1], id == NativeFscommand ? "" : "_self");
    FVM_Result result = FVM_OK;
    if (id == NativeFscommand)
    {
        values[0] = args[0];
        result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
    }
    else if (loader_instance(context, URLRequestType, args[0]))
    {
        result = fvm_object_get(context, args[0].object, "url", &values[0]);
    }
    else
    {
        return raise_error(context, NativeTypeError, "navigateToURL requires a URLRequest", FVM_AVM2_COERCION_ERROR);
    }
    if (count > 1 && result == FVM_OK)
    {
        values[1] = args[1];
        result = frame_.coerce_operand(values[1], StringType, FVM_AVM2_NO_CLASS, true);
    }
    fvm_value_undefined(&out);
    if (result != FVM_OK || !context->avm1_url.callback)
    {
        return result;
    }
    if (id == NativeNavigateToURL)
    {
        return fvm_exec_url(context, &values[0], &values[1], FVM_AVM1_URL_METHOD_NONE);
    }
    const size_t prefix = sizeof(CommandPrefix) - 1;
    const size_t length = fvm_value_string_size(&values[0]);
    fvm_detail::vector<char> bytes(prefix + length);
    std::memcpy(bytes.begin(), CommandPrefix, prefix);
    std::memcpy(bytes.begin() + prefix, values[0].string, length);
    FVM_Value url;
    result = fvm_value_string_bytes(&url, bytes.begin(), bytes.size());
    return result == FVM_OK ? fvm_exec_url(context, &url, &values[1], FVM_AVM1_URL_METHOD_NONE) : result;
}
}
