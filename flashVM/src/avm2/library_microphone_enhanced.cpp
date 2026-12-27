/* Copyright (c) 2026 bhgv
 * [GC:] EN: FP10.3 microphone options are copied into/from a shared C
 * mailbox. Neither AVM2 engine opens a device or claims DSP availability.
 * RU: Параметры микрофона FP10.3 копируются через общий C-обмен.
 * Ни один движок AVM2 не открывает устройство и не объявляет наличие DSP.
 */
#include "library_microphone_enhanced.hpp"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "library_values.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "core_members.hpp"
#include "abc_ids.h"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/avm1_microphone.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

/* EN: Slot order and types are shared by constructor, readers and writers.
 * RU: Порядок и типы слотов общие для конструктора, чтения и записи. */
const char *const fields[] = {"echoPath", "isVoiceDetected", "mode", "nonLinearProcessing"};
const Type types[] = {IntType, IntType, StringType, BooleanType};
const char *const modes[] = {"off", "fullDuplex", "halfDuplex", "headset", "speakerMute"};
const char *const constants[] = {"OFF", "FULL_DUPLEX", "HALF_DUPLEX", "HEADSET", "SPEAKER_MUTE"};


/* EN: Match the AS3 name to a slot; missing -> NO_METHOD.
 * RU: Сопоставить имя AS3 со слотом; отсутствие -> NO_METHOD. */
size_t field(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(fields) / sizeof(*fields); ++i)
    {
        if (core_name(name, fields[i]))
        {
            return i;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN: Match the constant name to its mode string index.
 * RU: Сопоставить имя константы с индексом строки режима. */
size_t mode_constant(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(constants) / sizeof(*constants); ++i)
    {
        if (core_name(name, constants[i]))
        {
            return i;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Materialize four typed scalar fields in a fresh managed object.
 * RU: Создать четыре типизированных скалярных поля в новом управляемом объекте. */
FVM_Result snapshot(FVM_Context *context, const FVM_MicrophoneEnhancedOptions &options, FVM_Value &out)
{
    const FVM_Result status = new_library_value(context, NativeMicrophoneEnhancedOptions, out);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, out.object);
    FVM_Value mode, nonlinear;
    fvm_value_string(&mode, modes[options.mode]);
    fvm_value_boolean(&nonlinear, options.non_linear_processing);
    out.object->indexed[LibraryFirst] = number(options.echo_path_ms);
    out.object->indexed[LibrarySecond] = number(options.is_voice_detected);
    out.object->indexed[LibraryThird] = mode;
    out.object->indexed[LibraryFourth] = nonlinear;
    return FVM_OK;
}


/* EN: Report the historical sealed read/write error in the current context.
 * RU: Сообщить историческую ошибку чтения/записи закрытого класса. */
FVM_Result unavailable(FVM_Context *context, bool write)
{
    return raise_error(context, NativeReferenceError, "Enhanced Microphone requires FP10.3",
        write ? FVM_AVM2_SEALED_WRITE_ERROR : FVM_AVM2_SEALED_READ_ERROR);
}
}



/* EN: Admit by the calling domain, not the root SWF.
 * RU: Допуск по вызывающему домену, не корневому SWF. */
bool enhanced_microphone_admitted(FVM_Context *context)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return movie && native_api_level(movie->swf_version, movie->api_profile) >= FVM_AVM2_API_FP10_3;
}



/* EN: Identify new fixed names for reflection without invoking accessors.
 * RU: Распознать новые фиксированные имена без вызова accessor. */
bool enhanced_microphone_trait(GlobalNative instance, GlobalNative klass, const FVM_Value &name)
{
    return (instance == NativeMicrophone && core_name(name, "enhancedOptions")) ||
        (klass == NativeMicrophone && core_name(name, "getEnhancedMicrophone")) ||
        (instance == NativeMicrophoneEnhancedOptions && field(name) != FVM_AVM2_NO_METHOD) ||
        (klass == NativeMicrophoneEnhancedMode && mode_constant(name) != FVM_AVM2_NO_METHOD);
}



/* [GC:] EN: Construct independent default options; count must be zero.
 * RU: Создать независимые параметры по умолчанию; count должен быть нулём. */
FVM_Result construct_enhanced_options(FVM_Context *context, size_t count, FVM_Value &out)
{
    if (count)
    {
        return raise_error(context, NativeArgumentError, "MicrophoneEnhancedOptions takes no arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_MicrophoneEnhancedOptions options;
    fvm_avm1_microphone_enhanced_init(&options);
    return snapshot(context, options, out);
}



/* EN: Read a fixed slot of the managed receiver by public name.
 * RU: Прочитать фиксированный слот получателя по открытому имени. */
FVM_Result read_enhanced_option(FVM_Object &receiver, const FVM_Value &name, FVM_Value &out)
{
    const size_t index = field(name);
    if (index == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    out = load_slot(&receiver, LibraryFirst + index);
    return FVM_OK;
}



/* [GC:] EN: Coerce input to the declared scalar type, then store it.
 * RU: Привести вход к объявленному скалярному типу и сохранить. */
FVM_Result write_enhanced_option(FVM_Object &receiver, const FVM_Value &name, const FVM_Value &value)
{
    const size_t index = field(name);
    if (index == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(receiver.owner, values);
    values[0] = value;
    const FVM_Result status = coerce(receiver.owner, values[0], types[index]);
    if (status == FVM_ERROR)
    {
        return raise_error(receiver.owner, NativeTypeError, "Invalid enhanced microphone option type",
            FVM_AVM2_COERCION_ERROR);
    }
    if (status == FVM_OK)
    {
        receiver.indexed[LibraryFirst + index] = values[0];
    }
    return status;
}



/* EN: Return a static string constant for an exact name.
 * RU: Вернуть строковую константу по точному имени. */
FVM_Result read_enhanced_mode(const FVM_Value &name, FVM_Value &out)
{
    const size_t index = mode_constant(name);
    return index == FVM_AVM2_NO_METHOD ? FVM_NOT_FOUND : fvm_value_string(&out, modes[index]);
}



/* [GC:] EN: Read confirmed device options as a snapshot or null.
 * RU: Прочитать подтверждённые параметры как снимок или null. */
FVM_Result read_enhanced_microphone(FVM_Context *context, FVM_Object *microphone, FVM_Value &out)
{
    if (!enhanced_microphone_admitted(context))
    {
        return unavailable(context, false);
    }
    FVM_MicrophoneEnhancedOptions options;
    fvm_avm1_microphone_enhanced_init(&options);
    const FVM_Result status = fvm_avm1_microphone_enhanced_read(context, microphone, &options);
    if (status == FVM_NOT_FOUND)
    {
        out = object(0);
        return FVM_OK;
    }
    return status == FVM_OK ? snapshot(context, options, out) : status;
}



/* EN: Copy/validate the record into the owner mailbox, no device call.
 * RU: Скопировать/проверить запись в обмен владельца, без вызова устройства. */
FVM_Result write_enhanced_microphone(FVM_Context *context, FVM_Object *microphone, const FVM_Value &value)
{
    if (!enhanced_microphone_admitted(context))
    {
        return unavailable(context, true);
    }
    FVM_MicrophoneEnhancedOptions options;
    fvm_avm1_microphone_enhanced_init(&options);
    FVM_Result status = fvm_avm1_microphone_enhanced_read(context, microphone, &options);
    if (status == FVM_NOT_FOUND)
    {
        return FVM_OK; /* EN/RU: No enhanced device / Нет enhanced-устройства. */
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (library_value_id(context, value) != NativeMicrophoneEnhancedOptions)
    {
        return raise_error(context, NativeTypeError, "MicrophoneEnhancedOptions required", FVM_AVM2_COERCION_ERROR);
    }
    FVM_Object *source = value.object;
    const FVM_Value mode = load_slot(source, LibraryThird);
    size_t index = 0;
    for (; index < sizeof(modes) / sizeof(*modes); ++index)
    {
        if (core_name(mode, modes[index]))
        {
            break;
        }
    }
    if (index == sizeof(modes) / sizeof(*modes))
    {
        return raise_error(context, NativeArgumentError, "Invalid enhanced microphone mode", 2008);
    }
    options.mode = static_cast<FVM_MicrophoneEnhancedMode>(index);
    options.echo_path_ms = static_cast<int>(load_slot(source, LibraryFirst).number);
    options.is_voice_detected = static_cast<int>(load_slot(source, LibrarySecond).number);
    options.non_linear_processing = load_slot(source, LibraryFourth).boolean;
    status = fvm_avm1_microphone_enhanced_request(context, microphone, &options);
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeArgumentError, "Unsupported enhanced microphone options", 2008) : status;
}
}
