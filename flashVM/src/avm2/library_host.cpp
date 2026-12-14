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
#include "library_services.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/sampler_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/avm1.h"
#include "flashvm/gc.h"
#include "flashvm/keyboard.h"
#include "flashvm/mouse.h"
#include <limits>

extern "C" FVM_Result fvm_exec_url(FVM_Context *, const FVM_Value *, const FVM_Value *, unsigned int);

namespace fvm_avm2
{
namespace
{
const char CommandPrefix[] = "FSCommand:"; /* Host URL sink's existing command protocol. */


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


/* EN: Report the build platform using the naming of the Player 9 API.
 * RU: Вернуть название платформы сборки в форме API Player 9. */
const char *platform()
{
#if defined(_WIN32)
    return "Windows";
#elif defined(__APPLE__)
    return "Mac OS";
#elif defined(__linux__)
    return "Linux";
#else
    return "Unknown";
#endif
}


/* EN: Report known host capabilities without probing the OS from a guest read.
 * RU: Вернуть известные возможности хоста без опроса ОС из гостевого чтения. */
FVM_Result capabilities(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "os"))
    {
        return fvm_value_string(&out, platform());
    }
    if (core_name(name, "manufacturer"))
    {
        return fvm_value_string(&out, "FlashVM");
    }
    if (core_name(name, "playerType"))
    {
        return fvm_value_string(&out, "StandAlone");
    }
    if (core_name(name, "screenColor"))
    {
        return fvm_value_string(&out, "color");
    }
    if (core_name(name, "language"))
    {
        return fvm_value_string(&out, "en");
    }
    if (core_name(name, "version"))
    {
#if defined(_WIN32)
        return fvm_value_string(&out, "WIN 9,0,115,0");
#elif defined(__APPLE__)
        return fvm_value_string(&out, "MAC 9,0,115,0");
#else
        return fvm_value_string(&out, "LNX 9,0,115,0");
#endif
    }
    if (core_name(name, "screenResolutionX") || core_name(name, "screenResolutionY"))
    {
        fvm_value_number(&out, core_name(name, "screenResolutionX") ? context->stage_view_width : context->stage_view_height);
        return FVM_OK;
    }
    if (core_name(name, "pixelAspectRatio") || core_name(name, "screenDPI"))
    {
        fvm_value_number(&out, core_name(name, "screenDPI") ? 96 : 1);
        return FVM_OK;
    }
    if (core_name(name, "isDebugger"))
    {
        fvm_value_boolean(&out, 1);
        return FVM_OK;
    }
    if (core_name(name, "hasAudio") || core_name(name, "hasStreamingAudio"))
    {
        fvm_value_boolean(&out, context->script_sound_callback != 0);
        return FVM_OK;
    }
    const char *const disabled[] = {"hasTLS", "hasScreenBroadcast", "hasIME", "hasPrinting", "hasAccessibility",
        "hasAudioEncoder", "hasScreenPlayback", "hasVideoEncoder", "avHardwareDisable", "isEmbeddedInAcrobat",
        "hasMP3", "hasStreamingVideo", "hasEmbeddedVideo", "localFileReadDisable"};
    for (size_t i = 0; i < sizeof(disabled) / sizeof(*disabled); ++i)
    {
        if (core_name(name, disabled[i]))
        {
            fvm_value_boolean(&out, 0);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Report known per-owner memory and encoding preference.
 * RU: Вернуть известный объём памяти владельца и выбранную кодировку. */
FVM_Result system(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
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


/* EN/RU: See library_host.hpp. / См. library_host.hpp. */
FVM_Result read_host_member(FVM_Context *context, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    switch (id)
    {
    case NativeKeyboard:
        return keyboard(context, name, out);
    case NativeCapabilities:
        return capabilities(context, name, out);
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
    if ((id == NativeKeyboard && core_name(name, "isAccessible")) ||
        (id == NativeMouse && (core_name(name, "show") || core_name(name, "hide"))) ||
        (id == NativeSystem && core_name(name, "gc")) ||
        (id == NativeAccessibility && core_name(name, "updateProperties")))
    {
        return 0;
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
    const size_t arity = host_method_arity(id, name);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (count != arity && !(id == NativeAccessibility && arity == 4 && count == 3))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of host method arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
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
        unsigned long reclaimed = 0;
        return fvm_gc_collect(context, &reclaimed);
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
