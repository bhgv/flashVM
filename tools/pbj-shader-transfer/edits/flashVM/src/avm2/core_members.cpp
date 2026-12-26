/* Copyright (c) 2026 bhgv
 * EN: Resolve AVM2 intrinsic namespaces and read scalar constants.
 * RU: Разрешать пространства встроенных операций AVM2 и читать константы.
 */
#include "amf_contracts.hpp"
#include "native_library.hpp"
#include "content_element.hpp"
#include "fte_config.hpp"
#include "fte_line_display.hpp"
#include "url_variables.hpp"
#include "global_functions.hpp"
#include "slot_records.hpp"
#include "payload_events.hpp"
#include "display_options.hpp"
#include "graphics_data_value.hpp"
#include "builtin_version.hpp"
#include "activation.hpp"
#include "activation_slots.hpp"
#include "amf3.hpp"
#include "array_sort_flags.h"
#include "bound_method.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "vector_value.hpp"
#include "utils3d.hpp"
#include "core_members.hpp"
#include "object_properties.hpp"
#include "library_files.hpp"
#include "library_sound_extract.hpp"
#include "date.hpp"
#include "../standard/date_constants.h"
#include "display_list.hpp"
#include "events.hpp"
#include "graphics.hpp"
#include "graphics_gradient.hpp"
#include "host_bindings.hpp"
#include "filters.hpp"
#include "font.hpp"
#include "loader.hpp"
#include "matrix.hpp"
#include "vector3d.hpp"
#include "matrix3d.hpp"
#include "perspective.hpp"
#include "display_transform.hpp"
#include "transform_spatial.hpp"
#include "regexp.hpp"
#include "timer.hpp"
#include "text_field.hpp"
#include "../avm1/encoding_constants.h"
#include "../core/string_internal.hpp"
#include "../standard/math_constants.h"
#include "flashvm/property.h"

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
    return id == NativeTextLine || swf10_option_class(id) || id == NativeFontType || id == NativeFont || id == NativeXml || id == NativeRef || id == NativeError || library_class(id) ||
        library_value_id(context, receiver) != NoNative ||
        record_value_id(context, receiver) != NoNative || url_variables(context, receiver) ||
        receiver.type == FVM_VALUE_STRING || receiver.type == FVM_VALUE_NUMBER || receiver.type == FVM_VALUE_BOOLEAN ||
        regex_pattern(context, receiver) ||
        vector_value(context, receiver) || byte_array(context, receiver) || fvm_date_calendar::native(context, receiver) ||
        projection_value(context, receiver) || id == NativeMatrix3D ||
        id == NativeVector3D || vector3d_value(context, receiver) || matrix3d_value(context, receiver) ||
        matrix_value(context, receiver) || transform_target(context, receiver) || graphics_owner(context, receiver) || timer_value(context, receiver) ||
        bitmap_value_type(context, receiver) != AnyType || filter_value_id(context, receiver) != NoNative ||
        id == NativeUtils3D || id == NativeString || id == NativeMath || id == NativeDate || id == NativePoint || id == NativeBitmapData ||
        loader_instance(context, FontType, receiver);
}


/* EN: Resolve constants declared by the exact native event class.
 * RU: Разрешить константы, объявленные конкретным нативным классом события. */
static FVM_Result read_event_constant(FVM_Context *context, const FVM_Value &receiver, GlobalNative id,
                                      const FVM_Value &key, FVM_Value &out)
{
    const FVM_Result payload = read_payload_constant(id, key, out);
    return payload == FVM_NOT_FOUND ? read_loader(context, receiver, key, out) : payload;
}


/* EN: Report the SDK length of an exact class constructor, or zero for other traits.
 * RU: Вернуть длину конструктора конкретного класса SDK либо ноль для других свойств. */
static unsigned int constructor_length(GlobalNative id, const FVM_Value &key)
{
    if (!core_name(key, "length"))
    {
        return 0;
    }
    if (id == NativeNamespace || id == NativeQName)
    {
        return 2;
    }
    if (id == NativeVector3D)
    {
        return 4;
    }
    if (id == NativeDate)
    {
        return FVM_DATE_ARGUMENT_LIMIT;
    }
    const bool global_error = (id >= NativeError && id <= NativeVerifyError) ||
        id == NativeDefinitionError || id == NativeUninitializedError;
    return global_error || id == NativeMatrix3D || id == NativeObject || id == NativeClass || id == NativeXml || id == NativeXmlList ||
        id == NativeFunction || id == NativeNumber || id == NativeInt || id == NativeUInt || id == NativeString ||
        id == NativeArray || id == NativeBoolean || id == NativeRegExp ? 1U : 0U;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
FVM_Result protect_core_constant(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key)
{
    const GlobalNative id = builtin_class_id(context, receiver);
    FVM_Value constant;
    if ((id == NativeTextLine && core_name(key, "MAX_LINE_WIDTH")) ||
        (url_variables(context, receiver) && url_variables_arity(key) != FVM_AVM2_NO_METHOD) ||
        (id == NativeMatrix3D && matrix3d_arity(key, true) != FVM_AVM2_NO_METHOD) ||
        (id == NativeUtils3D && utils3d_arity(key) != FVM_AVM2_NO_METHOD) ||
        (id == NativeVector3D && vector3d_member(key, true)) ||
        (id == NativeArray && read_array_option(key, constant) == FVM_OK) ||
        (id == NativeEndian && read_endian(key, constant) == FVM_OK) ||
        (id == NativeObjectEncoding && read_object_encoding_constant(key, constant) == FVM_OK) ||
        constructor_length(id, key) || (id == NativeProjection && core_name(key, "length")) ||
        (event_constructor(id) && read_event_constant(context, receiver, id, key, constant) == FVM_OK) ||
        (id == NativeEventPhase && read_event_phase(key, constant) == FVM_OK) ||
        (id == NativePixelSnapping && read_pixel_snapping(context, key, constant) == FVM_OK) ||
        ((id == NativePoint || id == NativeBitmapData) &&
            bitmap_arity(id == NativePoint ? PointType : BitmapDataType, key, true) != FVM_AVM2_NO_METHOD) ||
        (id == NativeFont && font_arity(key, true) != FVM_AVM2_NO_METHOD) ||
        (loader_instance(context, FontType, receiver) && font_property(key)) ||
        (option_class_name(id) && read_option_constant(id, key, constant) == FVM_OK) ||
        (text_option_class(id) && text_constant(context, id, key, constant) == FVM_OK) ||
        (gradient_option_class(id) && read_gradient_constant(id, key, constant) == FVM_OK) ||
        (filter_option_class(id) && read_filter_constant(id, key, constant) == FVM_OK))
    {
        return raise_error(context, NativeReferenceError, "Cannot write a builtin constant", FVM_AVM2_READ_ONLY_ERROR);
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
FVM_Result read_core_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out,
                            unsigned int version)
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
        return read_transform(*receiver.object, *target, key, out, version);
    }
    if (const FVM_Object *v = vector3d_value(context, receiver))
    {
        return read_vector3d(*v, key, out);
    }
    if (const FVM_Object *matrix = matrix_value(context, receiver))
    {
        return read_matrix(*matrix, key, out);
    }
    if (regex_pattern(context, receiver))
    {
        return read_regexp(context, receiver, key, out);
    }
    if (const VectorValue *vector = vector_value(context, receiver))
    {
        return read_vector(context, *vector, key, out);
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
    if (id == NativeTextLine && core_name(key, "MAX_LINE_WIDTH") && native_version_allowed(id, version))
    {
        fvm_value_number(&out, FVM_FTE_MAX_LINE_WIDTH);
        return FVM_OK;
    }
    const unsigned int length = constructor_length(id, key);
    if (length || (id == NativeProjection && core_name(key, "length")))
    {
        fvm_value_number(&out, length);
        return FVM_OK;
    }
    if (id == NativeVector3D)
    {
        return read_vector3d_axis(*receiver.object, key, out);
    }
    if (filter_option_class(id))
    {
        return read_filter_constant(id, key, out);
    }
    if (option_class_name(id))
    {
        return native_version_allowed(id, version) ? read_option_constant(id, key, out) : FVM_NOT_FOUND;
    }
    if (gradient_option_class(id))
    {
        return read_gradient_constant(id, key, out);
    }
    if (event_constructor(id))
    {
        return read_event_constant(context, receiver, id, key, out);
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
        return text_constant(context, id, key, out);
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
    return read_number_constant(id, key, out);
}


/* EN: Match the two zero-argument methods of a Boolean primitive.
 * RU: Сопоставить два метода примитива Boolean без аргументов. */
static size_t boolean_member_arity(const FVM_Value &key)
{
    return core_name(key, "toString") || core_name(key, "valueOf") ? 0 : FVM_AVM2_NO_METHOD;
}


#include "core_calls.inc"


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::read_core_property(const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out,
                                         bool as3_namespace)
{
    const Matrix3DData *matrix3d = matrix3d_value(script_.context, receiver);
    const ProjectionData *camera = projection_value(script_.context, receiver);
    FVM_Result read = camera ? ProjectionOperation(*this).read(*receiver.object, key, out) :
        matrix3d ? Matrix3DOperation(*this).read(*matrix3d, key, out) :
        LibraryOperation(*this).contextual(receiver, key, out);
    if (read == FVM_NOT_FOUND)
    {
        read = read_core_member(script_.context, receiver, key, out, script_.movie.swf_version);
    }
    if (read != FVM_NOT_FOUND)
    {
        return read;
    }
    const bool font_type = builtin_class_id(script_.context, receiver) == NativeFontType;
    if (font_type && core_name(key, "EMBEDDED_CFF"))
    {
        return raise_error(script_.context, NativeReferenceError, "FontType.EMBEDDED_CFF requires SWF 10", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (font_type || shader_class(library_value_id(script_.context, receiver)) || swf10_option_class(builtin_class_id(script_.context, receiver)) ||
        graphics_data_object(library_value_id(script_.context, receiver)) ||
        library_value_id(script_.context, receiver) == NativeFontDescription ||
        library_value_id(script_.context, receiver) == NativeElementFormat ||
        library_value_id(script_.context, receiver) == NativeFontMetrics ||
        fte_config_class(library_value_id(script_.context, receiver)) ||
        fte_config_class(builtin_class_id(script_.context, receiver)) ||
        content_element_class(library_value_id(script_.context, receiver)) ||
        content_element_class(builtin_class_id(script_.context, receiver)) ||
        library_value_id(script_.context, receiver) == NativeFileReference ||
        library_value_id(script_.context, receiver) == NativeSound)
    {
        read = read_object_property(script_, receiver, key, out);
        if (read != FVM_NOT_FOUND)
        {
            return read;
        }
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
    if (id == NativeLoaderInfo && core_name(key, "getLoaderInfoByDefinition"))
    {
        return bind_core_method(script_, receiver, key, 1, out);
    }
    const bool array = array_receiver(script_.context, receiver);
    const Type bitmap = bitmap_value_type(script_.context, receiver);
    const size_t arity = array ? array_member_arity(key) :
        regex_pattern(script_.context, receiver) ? regexp_arity(key) :
        vector_value(script_.context, receiver) ? vector_arity(key) :
        byte_array(script_.context, receiver) ? byte_array_arity(key) :
        fvm_date_calendar::native(script_.context, receiver) ? date_arity(key, false) :
        id == NativeDate ? date_arity(key, true) :
        graphics_owner(script_.context, receiver) ? graphics_arity(key, script_.movie.swf_version) :
        camera && core_name(key, "toMatrix3D") ? 0 :
        id == NativeMatrix3D ? matrix3d_arity(key, true) :
        matrix3d ? matrix3d_arity(key) :
        matrix_value(script_.context, receiver) ? matrix_arity(key) :
        transform_target(script_.context, receiver) ? spatial_transform_arity(key, script_.movie.swf_version) :
        (id == NativeVector3D || vector3d_value(script_.context, receiver)) ?
            vector3d_arity(key, id == NativeVector3D) :
        timer_value(script_.context, receiver) ? timer_arity(key) :
        bitmap != AnyType ? bitmap_arity(bitmap, key) :
        (id == NativePoint || id == NativeBitmapData) ?
            bitmap_arity(id == NativePoint ? PointType : BitmapDataType, key, true) :
        url_variables(script_.context, receiver) ? url_variables_arity(key) :
        record_clone(script_.context, receiver, key) ||
            (filter_value_id(script_.context, receiver) != NoNative && core_name(key, "clone")) ? 0 :
        receiver.type == FVM_VALUE_STRING ? string_member_arity(key) :
        receiver.type == FVM_VALUE_NUMBER ? number_member_arity(key) :
        receiver.type == FVM_VALUE_BOOLEAN ? boolean_member_arity(key) :
        id == NativeUtils3D ? utils3d_arity(key) :
        id == NativeMath ? math_member_arity(key) :
        id == NativeFont || loader_instance(script_.context, FontType, receiver) ? font_arity(key, id == NativeFont) :
        id == NativeString && core_name(key, "fromCharCode") ? 0 : FVM_AVM2_NO_METHOD;
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return shader_dynamic(library_value_id(script_.context, receiver)) ? (fvm_value_undefined(&out), FVM_OK) : FVM_NOT_FOUND;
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
