/* Copyright (c) 2026 bhgv
 * EN: Resolve AVM2 intrinsic namespaces and read scalar constants.
 * RU: Разрешать пространства встроенных операций AVM2 и читать константы.
 */
#include "amf_contracts.hpp"
#include "native_library.hpp"
#include "url_variables.hpp"
#include "global_functions.hpp"
#include "slot_records.hpp"
#include "payload_events.hpp"
#include "display_options.hpp"
#include "activation.hpp"
#include "amf3.hpp"
#include "array_sort_flags.h"
#include "bound_method.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "date.hpp"
#include "display_list.hpp"
#include "events.hpp"
#include "graphics.hpp"
#include "graphics_gradient.hpp"
#include "host_bindings.hpp"
#include "filters.hpp"
#include "font.hpp"
#include "loader.hpp"
#include "matrix.hpp"
#include "display_transform.hpp"
#include "regexp.hpp"
#include "timer.hpp"
#include "text_field.hpp"
#include "../avm1/encoding_constants.h"
#include "../core/numeric_constants.h"
#include "../core/string_internal.hpp"
#include "../standard/math_constants.h"
#include "flashvm/property.h"
#include <limits>

namespace fvm_avm2
{


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
FVM_Value core_member_key(const FVM_AVM2Movie &movie, const Property &binding, bool binary)
{
    FVM_Value key = binding.member;
    if (key.type != FVM_VALUE_STRING && (binding.as3_member || (binary && binding.byte_array_member)))
    {
        const TraitKey &member = movie.member_names[binding.names];
        fvm_value_string_bytes(&key, member.text, member.length);
    }
    return key;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
FVM_Value amf_member_key(const FVM_AVM2Movie &movie, const Property &binding, const FVM_Value &receiver)
{
    const GlobalNative id = library_value_id(movie.owner, receiver);
    FVM_Value key = core_member_key(movie, binding, byte_array(movie.owner, receiver) != 0 ||
        id == NativeObjectInput || id == NativeObjectOutput || id == NativeSocket);
    if (key.type != FVM_VALUE_STRING && binding.name_count == 1 &&
        id == NativeDynamicPropertyOutput)
    {
        const TraitKey &member = movie.member_names[binding.names];
        FVM_Value candidate;
        fvm_value_string_bytes(&candidate, member.text, member.length);
        if (amf_dynamic_output_key(movie, member.space, candidate))
        {
            key = candidate;
        }
    }
    return key;
}


bool core_name(const FVM_Value &key, const char *name)
{
    const size_t size = std::strlen(name);
    return key.type == FVM_VALUE_STRING && fvm_string_size(key) == size &&
        !std::memcmp(key.string, name, size);
}


/* EN: Return one of the shared Math constants by exact name.
 * RU: Вернуть общую константу Math по точному имени. */
static FVM_Result read_math(const FVM_Value &key, FVM_Value &out)
{
    const char *const names[] = {"E", "LN10", "LN2", "LOG10E", "LOG2E", "PI", "SQRT1_2", "SQRT2"};
    const double values[] = {FVM_MATH_CONSTANT_E, FVM_MATH_CONSTANT_LN10, FVM_MATH_CONSTANT_LN2,
        FVM_MATH_CONSTANT_LOG10E, FVM_MATH_CONSTANT_LOG2E, FVM_MATH_CONSTANT_PI,
        FVM_MATH_CONSTANT_SQRT1_2, FVM_MATH_CONSTANT_SQRT2};
    for (size_t i = 0; i < FVM_MATH_CONSTANT_COUNT; ++i)
    {
        if (core_name(key, names[i]))
        {
            fvm_value_number(&out, values[i]);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Match the five named Array options and set out to the corresponding flag.
 * RU: Сопоставить пять имён параметров Array и записать их флаг в out. */
static FVM_Result read_array_option(const FVM_Value &key, FVM_Value &out)
{
    const char *const names[] = {"CASEINSENSITIVE", "DESCENDING", "UNIQUESORT", "RETURNINDEXEDARRAY", "NUMERIC"};
    const unsigned long flags[] = {FVM_AVM2_ARRAY_CASE_INSENSITIVE, FVM_AVM2_ARRAY_DESCENDING,
        FVM_AVM2_ARRAY_UNIQUE_SORT, FVM_AVM2_ARRAY_RETURN_INDICES, FVM_AVM2_ARRAY_NUMERIC};
    for (size_t i = 0; i < sizeof(flags) / sizeof(*flags); ++i)
    {
        if (core_name(key, names[i]))
        {
            fvm_value_number(&out, flags[i]);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Read a public EventPhase constant into out, or return NOT_FOUND for key.
 * RU: Прочитать открытую константу EventPhase в out либо вернуть NOT_FOUND для key. */
static FVM_Result read_event_phase(const FVM_Value &key, FVM_Value &out)
{
    const char *const names[] = {"CAPTURING_PHASE", "AT_TARGET", "BUBBLING_PHASE"};
    const unsigned int phases[] = {FVM_AVM2_EVENT_CAPTURE, FVM_AVM2_EVENT_AT_TARGET, FVM_AVM2_EVENT_BUBBLE};
    for (size_t i = 0; i < sizeof(phases) / sizeof(*phases); ++i)
    {
        if (core_name(key, names[i]))
        {
            fvm_value_number(&out, phases[i]);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
bool intrinsic_receiver(FVM_Context *context, const FVM_Value &receiver)
{
    const GlobalNative id = builtin_class_id(context, receiver);
    return id == NativeFont || id == NativeXml || library_class(id) || library_value_id(context, receiver) != NoNative ||
        record_value_id(context, receiver) != NoNative || url_variables(context, receiver) ||
        receiver.type == FVM_VALUE_STRING || regex_pattern(context, receiver) ||
        byte_array(context, receiver) || fvm_date_calendar::native(context, receiver) ||
        matrix_value(context, receiver) || graphics_owner(context, receiver) || timer_value(context, receiver) ||
        bitmap_value_type(context, receiver) != AnyType || filter_value_id(context, receiver) != NoNative ||
        id == NativeString || id == NativeMath || id == NativeDate || loader_instance(context, FontType, receiver);
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
FVM_Result protect_core_constant(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key)
{
    const GlobalNative id = builtin_class_id(context, receiver);
    FVM_Value constant;
    if ((url_variables(context, receiver) && url_variables_arity(key) != FVM_AVM2_NO_METHOD) ||
        (id == NativeArray && read_array_option(key, constant) == FVM_OK) ||
        (id == NativeEndian && read_endian(key, constant) == FVM_OK) ||
        (id == NativeObjectEncoding && read_object_encoding_constant(key, constant) == FVM_OK) ||
        (id == NativeEventPhase && read_event_phase(key, constant) == FVM_OK) ||
        (id == NativePixelSnapping && read_pixel_snapping(context, key, constant) == FVM_OK) ||
        (id == NativeFont && font_arity(key, true) != FVM_AVM2_NO_METHOD) ||
        (loader_instance(context, FontType, receiver) && font_property(key)) ||
        (option_class_name(id) && read_option_constant(id, key, constant) == FVM_OK) ||
        (payload_event_class(id) && read_payload_constant(id, key, constant) == FVM_OK) ||
        (text_option_class(id) && text_constant(id, key, constant) == FVM_OK) ||
        (gradient_option_class(id) && read_gradient_constant(id, key, constant) == FVM_OK) ||
        (filter_option_class(id) && read_filter_constant(id, key, constant) == FVM_OK))
    {
        return raise_error(context, NativeReferenceError, "Cannot write a builtin constant", FVM_AVM2_READ_ONLY_ERROR);
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
FVM_Result read_core_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out)
{
    const FVM_Result library = read_library_member(context, receiver, key, out);
    if (library != FVM_NOT_FOUND)
    {
        return library;
    }
    if (loader_instance(context, FontType, receiver))
    {
        return read_font(*receiver.object, key, out);
    }
    if (record_value_id(context, receiver) != NoNative)
    {
        return read_record(context, receiver, key, out);
    }
    const GlobalNative filter = filter_value_id(context, receiver);
    if (filter != NoNative)
    {
        return read_filter_property(*receiver.object, filter, key, out);
    }
    const FVM_Result bitmap = read_bitmap_value(context, receiver, key, out);
    if (bitmap != FVM_NOT_FOUND)
    {
        return bitmap;
    }
    if (const FVM_Object *timer = timer_value(context, receiver))
    {
        return read_timer(*timer, key, out);
    }
    if (FVM_Object *target = transform_target(context, receiver))
    {
        return read_transform(*receiver.object, *target, key, out);
    }
    if (const FVM_Object *matrix = matrix_value(context, receiver))
    {
        return read_matrix(*matrix, key, out);
    }
    if (regex_pattern(context, receiver))
    {
        return read_regexp(context, receiver, key, out);
    }
    const ByteArray *bytes = byte_array(context, receiver);
    if (bytes)
    {
        return read_byte_array(*bytes, key, out);
    }
    const FVM_Object *date = fvm_date_calendar::native(context, receiver);
    if (date)
    {
        return read_date_property(*date, key, out);
    }
    if (receiver.type == FVM_VALUE_STRING && core_name(key, "length"))
    {
        size_t length;
        const FVM_Result status = fvm_string_unit_count(receiver, length);
        if (status == FVM_OK)
        {
            fvm_value_number(&out, static_cast<double>(length));
        }
        return status;
    }
    const GlobalNative id = builtin_class_id(context, receiver);
    if (filter_option_class(id))
    {
        return read_filter_constant(id, key, out);
    }
    if (option_class_name(id))
    {
        return read_option_constant(id, key, out);
    }
    if (gradient_option_class(id))
    {
        return read_gradient_constant(id, key, out);
    }
    if (payload_event_class(id))
    {
        return read_payload_constant(id, key, out);
    }
    if (id == NativeEndian)
    {
        return read_endian(key, out);
    }
    if (id == NativeObjectEncoding)
    {
        if (core_name(key, "dynamicPropertyWriter"))
        {
            out = dynamic_property_writer(*receiver.object);
            return FVM_OK;
        }
        return read_object_encoding_constant(key, out);
    }
    if (id == NativeEventPhase)
    {
        return read_event_phase(key, out);
    }
    if (id == NativePixelSnapping)
    {
        return read_pixel_snapping(context, key, out);
    }
    if (text_option_class(id))
    {
        return text_constant(id, key, out);
    }
    if (id == NativeByteArray && core_name(key, "defaultObjectEncoding"))
    {
        fvm_value_number(&out, byte_array_default_encoding(*receiver.object));
        return FVM_OK;
    }
    if (id == NativeMath)
    {
        return read_math(key, out);
    }
    if (id == NativeArray)
    {
        return read_array_option(key, out);
    }
    if (id != NativeNumber && id != NativeInt && id != NativeUInt)
    {
        return FVM_NOT_FOUND;
    }
    double value;
    if (core_name(key, "MIN_VALUE"))
    {
        value = id == NativeNumber ? std::numeric_limits<double>::denorm_min() :
            id == NativeInt ? FVM_INT32_MIN_NUMBER : 0;
    }
    else if (core_name(key, "MAX_VALUE"))
    {
        value = id == NativeNumber ? std::numeric_limits<double>::max() :
            id == NativeInt ? FVM_INT32_MAX_NUMBER : FVM_UINT32_MAX_NUMBER;
    }
    else if (id == NativeNumber && core_name(key, "NaN"))
    {
        value = std::numeric_limits<double>::quiet_NaN();
    }
    else if (id == NativeNumber && core_name(key, "POSITIVE_INFINITY"))
    {
        value = std::numeric_limits<double>::infinity();
    }
    else if (id == NativeNumber && core_name(key, "NEGATIVE_INFINITY"))
    {
        value = -std::numeric_limits<double>::infinity();
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_number(&out, value);
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_core_member(const FVM_Value &receiver, const FVM_Value &key,
                                       size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (key.type != FVM_VALUE_STRING)
    {
        return FVM_NOT_FOUND;
    }
    bool synthetic;
    if (receiver.type == FVM_VALUE_OBJECT &&
        extension_method_arity(script_.context, receiver.object, key, synthetic) != FVM_AVM2_NO_METHOD)
    {
        return call_native(script_.context, receiver, key, static_cast<unsigned int>(count), args, out);
    }
    if (library_method_arity(script_.context, receiver, key) != FVM_AVM2_NO_METHOD)
    {
        return LibraryOperation(*this).call(receiver, key, count, args, out);
    }
    if (url_variables(script_.context, receiver) && url_variables_arity(key) != FVM_AVM2_NO_METHOD)
    {
        return QueryOperation(*this).call(*receiver.object, url_variables_arity(key), count, args, out);
    }
    if (record_clone(script_.context, receiver, key))
    {
        return clone_record(*receiver.object, count, out);
    }
    if (filter_value_id(script_.context, receiver) != NoNative && core_name(key, "clone"))
    {
        return clone_filter(*receiver.object, count, out);
    }
    if (receiver.type == FVM_VALUE_STRING)
    {
        return call_string(receiver, key, count, args, out);
    }
    if (regex_pattern(script_.context, receiver))
    {
        return RegexOperation(*this).method(receiver, key, count, args, out);
    }
    ByteArray *bytes = byte_array(script_.context, receiver);
    if (bytes)
    {
        return ByteArrayOperation(*this).method(*bytes, key, count, args, out);
    }
    FVM_Object *date = fvm_date_calendar::native(script_.context, receiver);
    if (date)
    {
        return DateOperation(*this).method(*date, key, count, args, out);
    }
    FVM_Object *clip = graphics_owner(script_.context, receiver);
    if (clip)
    {
        return GraphicsOperation(*this).method(*clip, key, count, args, out);
    }
    if (FVM_Object *matrix = matrix_value(script_.context, receiver))
    {
        return MatrixOperation(*this).method(*matrix, key, count, args, out);
    }
    if (array_receiver(script_.context, receiver))
    {
        return visit_array(receiver, key, count, args, out);
    }
    if (FVM_Object *timer = timer_value(script_.context, receiver))
    {
        if (timer_arity(key) != FVM_AVM2_NO_METHOD)
        {
            return TimerOperation(*this).method(*timer, key, count, out);
        }
    }
    const Type bitmap = bitmap_value_type(script_.context, receiver);
    if (bitmap != AnyType)
    {
        return BitmapOperation(*this).method(*receiver.object, bitmap, key, count, args, out);
    }
    if (script_.owns(receiver))
    {
        const GlobalNative member = bound_global_function(key);
        if (member != NoNative)
        {
            return call_global_function(member, count, args, out);
        }
    }
    const GlobalNative id = builtin_class_id(script_.context, receiver);
    if ((id == NativeFont || loader_instance(script_.context, FontType, receiver)) &&
        font_arity(key, id == NativeFont) != FVM_AVM2_NO_METHOD)
    {
        return FontOperation(*this).call(receiver, key, count, args, out);
    }
    if (id == NativeDate)
    {
        return DateOperation(*this).static_method(key, count, args, out);
    }
    if (id == NativeMath)
    {
        return call_math(key, count, args, out);
    }
    if (id == NativeString && core_name(key, "fromCharCode"))
    {
        return string_from_codes(count, args, out);
    }
    if (event_arity(script_.context, receiver, key) != FVM_AVM2_NO_METHOD)
    {
        return EventOperation(*this).call(*receiver.object, key, count, args, out);
    }
    if (loader_instance(script_.context, DisplayObjectType, receiver) && has_display_method(receiver.object, key))
    {
        return DisplayOperation(*this).call(*receiver.object, key, count, args, out);
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::read_core_property(const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out,
                                         bool as3_namespace)
{
    FVM_Result read = LibraryOperation(*this).contextual(receiver, key, out);
    if (read == FVM_NOT_FOUND)
    {
        read = read_core_member(script_.context, receiver, key, out);
    }
    if (read != FVM_NOT_FOUND)
    {
        return read;
    }
    const FVM_Result extension = read_extension_method(script_, receiver, key, out);
    if (extension != FVM_NOT_FOUND)
    {
        return extension;
    }
    const GlobalNative id = builtin_class_id(script_.context, receiver);
    const size_t library = library_method_arity(script_.context, receiver, key);
    if (library != FVM_AVM2_NO_METHOD)
    {
        return bind_core_method(script_, receiver, key, library, out);
    }
    const bool array = array_receiver(script_.context, receiver);
    const Type bitmap = bitmap_value_type(script_.context, receiver);
    const size_t arity = array ? array_member_arity(key) :
        regex_pattern(script_.context, receiver) ? regexp_arity(key) :
        byte_array(script_.context, receiver) ? byte_array_arity(key) :
        fvm_date_calendar::native(script_.context, receiver) ? date_arity(key, false) :
        id == NativeDate ? date_arity(key, true) :
        graphics_owner(script_.context, receiver) ? graphics_arity(key) :
        matrix_value(script_.context, receiver) ? matrix_arity(key) :
        timer_value(script_.context, receiver) ? timer_arity(key) :
        bitmap != AnyType ? bitmap_arity(bitmap, key) :
        url_variables(script_.context, receiver) ? url_variables_arity(key) :
        record_clone(script_.context, receiver, key) ||
            (filter_value_id(script_.context, receiver) != NoNative && core_name(key, "clone")) ? 0 :
        receiver.type == FVM_VALUE_STRING ? string_member_arity(key) :
        id == NativeMath ? math_member_arity(key) :
        id == NativeFont || loader_instance(script_.context, FontType, receiver) ? font_arity(key, id == NativeFont) :
        id == NativeString && core_name(key, "fromCharCode") ? 0 : FVM_AVM2_NO_METHOD;
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (array && !as3_namespace)
    {
        int own = 0;
        const FVM_Result status = fvm_object_has_own_bytes(script_.context, receiver.object, key.string,
                                                         fvm_string_size(key), &own);
        if (status != FVM_OK)
        {
            return status;
        }
        if (own)
        {
            return get_native(script_.context, receiver, key, out);
        }
    }
    FVM_Value bound = receiver;
    if (array && !as3_namespace)
    {
        fvm_value_undefined(&bound);
    }
    return bind_core_method(script_, bound, key, arity, out);
}


}
