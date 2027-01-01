/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve public dynamic keys without exposing fixed slot storage.
 * RU: Разрешать публичные динамические ключи без доступа к фиксированному хранилищу.
 */
#include "air51_sequences.hpp"
#include "extension_info.hpp"
#include "standard_workers.hpp"
#include "game_input.hpp"
#include "audio_output.hpp"
#include "library_microphone_enhanced.hpp"
#include "library_connections.hpp"
#include "library_gc_hint.hpp"
#include "stage_video_objects.hpp"
#include "stage3d_objects.hpp"
#include "socket.hpp"
#include "proxy.hpp"
#include "library_values.hpp"
#include "shader_value.hpp"
#include "library_files.hpp"
#include "library_sound_extract.hpp"
#include "fte_style_members.hpp"
#include "content_element.hpp"
#include "loader_state.hpp"
#include "native_library.hpp"
#include "native_prototypes.hpp"
#include "library_dictionary.hpp"
#include "numeric_index.hpp"
#include "url_variables.hpp"
#include "slot_records.hpp"
#include "activation.hpp"
#include "external_classes.hpp"
#include "array_instance.hpp"
#include "bitmap.hpp"
#include "byte_array.hpp"
#include "vector_value.hpp"
#include "utils3d.hpp"
#include "date.hpp"
#include "display_list.hpp"
#include "events.hpp"
#include "filters.hpp"
#include "event_members.hpp"
#include "font.hpp"
#include "graphics.hpp"
#include "graphics_path_value.hpp"
#include "matrix.hpp"
#include "vector3d.hpp"
#include "matrix3d.hpp"
#include "perspective.hpp"
#include "display_transform.hpp"
#include "transform_spatial.hpp"
#include "core_members.hpp"
#include "builtin_version.hpp"
#include "air_permissions.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "object_properties.hpp"
#include "regexp.hpp"
#include "stage.hpp"
#include "text_field.hpp"
#include "timer.hpp"
#include "xml_value.hpp"
#include "../avm1/member_key.hpp"
#include "flashvm/property.h"
#include "../capi/variable_refs.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Restrict the ordinary property API to data objects and live cell views.
 * RU: Разрешить обычный API свойств для объектов данных и представлений ячеек. */
bool public_data(const FVM_Object &object)
{
    return object.resource_kind == FVM_RESOURCE_OBJECT || object.resource_kind == FVM_RESOURCE_ARRAY ||
        object.resource_kind == FVM_RESOURCE_STYXRPC_CELL_VIEW;
}



}


#include "dynamic_access.inc"


/* [GC:] EN/RU: See activation_property.inc. / См. activation_property.inc. */
FVM_Result Activation::null_property_receiver(FVM_ValueType receiver, const FVM_Value *key)
{
    XmlName qualified;
    if (key && !xml_qname(script_.context, *key, qualified))
    {
        FVM_Value name = *key;
        const FVM_Result result = coerce_operand(name, StringType, FVM_AVM2_NO_CLASS, true);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const bool null = receiver == FVM_VALUE_NULL;
    return raise_error(script_.context, NativeTypeError,
        null ? "Cannot access a null object" : "Cannot access an undefined object",
        null ? FVM_AVM2_NULL_PROPERTY_ERROR : FVM_AVM2_UNDEFINED_PROPERTY_ERROR);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::remove_property(const FVM_Value &receiver, const FVM_Value &name,
                                       const ClassMember *fixed, FVM_Value &out)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != script_.context)
    {
        return raise_error(script_.context, NativeTypeError, "Cannot delete property on this value", FVM_AVM2_NULL_PROPERTY_ERROR);
    }
    if (dictionary_value(script_.context, receiver))
    {
        dictionary_erase(*receiver.object, name);
        fvm_value_boolean(&out, 1);
        return FVM_OK;
    }
    if (!fixed && vector_value(script_.context, receiver) && vector_index_name(name))
    {
        /* EN: Delete addresses dynamic properties. Numeric Vector slots stay packed.
         * RU: Delete обращается к динамическим свойствам. Плотные ячейки Vector сохраняются. */
        fvm_value_boolean(&out, true);
        return FVM_OK;
    }
    int deleted = 0;
    FVM_Result result = FVM_OK;
    if ((loader_instance(script_.context, FontType, receiver) && font_property(name)) ||
        event_native_member(event_native_receiver(script_.context, receiver), name))
    {
        fvm_value_boolean(&out, false);
        return FVM_OK;
    }
    if (!fixed && proxy_receiver(script_.movie, receiver))
    {
        return ProxyOperation(*this).call(receiver, ProxyDelete, name, 0, 0, out);
    }
    const GlobalNative shader = library_value_id(script_.context, receiver);
    if (!fixed && shader_dynamic(shader) && name.type == FVM_VALUE_STRING)
    {
        const bool removable = !shader_fixed(shader, name);
        const FVM_Result status = removable ? delete_dynamic(receiver.object, name) : FVM_OK;
        if (status == FVM_OK)
        {
            fvm_value_boolean(&out, removable);
        }
        return status;
    }
    if (!fixed && name.type == FVM_VALUE_STRING)
    {
        const FVM_AVM2Movie *domain = instance_domain(script_.context, receiver);
        const Instance target = domain ? instance(*domain, receiver) : Instance();
        const TraitKey trait = {domain ? domain->public_namespace : 0, name.string, fvm_value_string_size(&name)};
        const bool linked = target.storage && inherited_public_member(*domain, target.index, trait, AnyMember);
        if (linked)
        {
            fvm_value_boolean(&out, false);
            return FVM_OK;
        }
        if (target.storage && !array_instance_fields(receiver.object) && !domain->classes[target.index].sealed)
        {
            const bool clip = display_matches(receiver.object, MovieClipType);
            if (loader_instance(script_.context, DisplayObjectType, receiver) &&
                (has_display_property(receiver.object, name, clip, script_.movie.swf_version) || has_display_method(receiver.object, name, script_.movie.swf_version)))
            {
                fvm_value_boolean(&out, false);
                return FVM_OK;
            }
            result = delete_dynamic(target.storage, name);
            deleted = result == FVM_OK;
        }
        else if (native_data_object(script_.context, receiver.object) && !sealed_array(*receiver.object))
        {
            result = fvm_object_delete_bytes(script_.context, receiver.object, name.string,
                                              fvm_value_string_size(&name), &deleted);
        }
    }
    if (result == FVM_OK)
    {
        fvm_value_boolean(&out, deleted != 0);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::has_public_member(const FVM_Value &receiver, const FVM_Value &name, int &present)
{
    FVM_Context *context = script_.context;
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object)
    {
        present = receiver.type == FVM_VALUE_STRING &&
            (core_name(name, "length") || string_member_arity(name) != FVM_AVM2_NO_METHOD ||
                air51_sequence_arity(context, name, true) != FVM_AVM2_NO_METHOD);
        return FVM_OK;
    }
    const GlobalNative native = builtin_class_id(context, receiver);
    const GlobalNative library = library_value_id(context, receiver);
    /* EN: Recognize the same StageVideo traits used by runtime dispatch.
     * RU: Распознавать те же трейты StageVideo, что и при исполнении. */
    if (air_permission_member(native, receiver, name))
    {
        present = air_permissions_admitted(context);
        return FVM_OK;
    }
    if (native == NativeByteArray && binary_text_member(name, true))
    {
        present = binary_text_arity(context, name, true) != FVM_AVM2_NO_METHOD;
        return FVM_OK;
    }
    if (native == NativeEvent)
    {
        FVM_Value constant;
        present = read_core_member(context, receiver, name, constant, script_.movie.swf_version,
            script_.movie.api_profile) == FVM_OK || object_property_arity(name) != FVM_AVM2_NO_METHOD ||
            core_name(name, "constructor");
        return FVM_OK;
    }
    if (enhanced_microphone_trait(library, native, name))
    {
        present = enhanced_microphone_admitted(context);
        return FVM_OK;
    }
    if (system_gc_hint_trait(native, name))
    {
        present = system_gc_hint_admitted(context);
        return FVM_OK;
    }
    if (library == NativeNetStream && core_name(name, "dispose"))
    {
        present = net_stream_dispose_admitted(context);
        return FVM_OK;
    }
    if (library == NativeSocket)
    {
        present = socket_member(*receiver.object, name) || object_property_arity(name) != FVM_AVM2_NO_METHOD ||
            core_name(name, "constructor");
        return FVM_OK;
    }
    if (library == NativeExtensionInfo && extension_info_member(name))
    {
        present = extension_info_admitted(context);
        return FVM_OK;
    }
    if ((audio_output_class(library) && audio_output_member(library, true, name)) ||
        (audio_output_class(native) && audio_output_member(native, false, name)))
    {
        present = audio_output_admitted(context);
        return FVM_OK;
    }
    if ((game_input_class(library) && game_input_member(library, true, name)) ||
        (game_input_class(native) && game_input_member(native, false, name)))
    {
        present = game_input_admitted(context);
        return FVM_OK;
    }
    if (stage3d_versioned_constant_class(native))
    {
        FVM_Value constant;
        present = read_stage3d_versioned_constant(context, native, name, constant) == FVM_OK ||
            object_property_arity(name) != FVM_AVM2_NO_METHOD || core_name(name, "constructor");
        return FVM_OK;
    }
    if (stage3d_class(library) && stage3d_member(library, name, context))
    {
        present = 1;
        return FVM_OK;
    }
    if (standard_worker_class(library) || standard_worker_class(native))
    {
        present = (standard_worker_admitted(context, standard_worker_class(library) ? library : native) && standard_worker_member(standard_worker_class(library) ? library : native, standard_worker_class(library), name)) ||
            ((library == NativeStandardWorker || library == NativeStandardMessageChannel) && event_native_member(NativeEventDispatcher, name)) ||
            object_property_arity(name) != FVM_AVM2_NO_METHOD || core_name(name, "constructor");
        return FVM_OK;
    }
    if (library == NativeStageVideo)
    {
        present = stage_video_member(context, name) || object_property_arity(name) != FVM_AVM2_NO_METHOD ||
            core_name(name, "constructor");
        return FVM_OK;
    }
    if (shader_class(library))
    {
        bool own = false;
        const FVM_Result status = shader_dynamic(library) ? has_dynamic(receiver.object, name, own) : FVM_OK;
        present = own || shader_fixed(library, name) || library_method_arity(context, receiver, name) != FVM_AVM2_NO_METHOD ||
            object_property_arity(name) != FVM_AVM2_NO_METHOD;
        return status;
    }
    /* EN: Recognize FTE fixed names without invoking a getter or allocating a method.
     * RU: Распознать фиксированные имена FTE без геттера или выделения метода. */
    if (fte_style_class(library) || content_element_class(library))
    {
        present = fte_style_member(library, name) || content_element_property(library, name) ||
            content_element_arity(library, name) != FVM_AVM2_NO_METHOD ||
            core_name(name, "constructor") || object_property_arity(name) != FVM_AVM2_NO_METHOD;
        return FVM_OK;
    }
    if (library_value_id(context, receiver) == NativeFileReference && file_load_member(name))
    {
        present = file_load_supported(context);
        return FVM_OK;
    }
    if (library_value_id(context, receiver) == NativeSound && sound_extract_member(name))
    {
        present = sound_extract_supported(context);
        return FVM_OK;
    }
    /* EN: Graphics method presence uses the same version gate as dispatch.
     * RU: Наличие методов Graphics использует тот же допуск, что и вызов. */
    if (library == NativeGraphicsPath)
    {
        present = graphics_path_property(name) || graphics_path_arity(name, context) != FVM_AVM2_NO_METHOD ||
            core_name(name, "constructor") || object_property_arity(name) != FVM_AVM2_NO_METHOD;
        return FVM_OK;
    }
    if (graphics_owner(context, receiver))
    {
        present = graphics_arity(name, script_.movie.swf_version) != FVM_AVM2_NO_METHOD ||
            object_property_arity(name) != FVM_AVM2_NO_METHOD;
        return FVM_OK;
    }
    if (projection_value(context, receiver))
    {
        present = projection_member(name);
        return FVM_OK;
    }
    if (matrix3d_value(context, receiver))
    {
        present = matrix3d_member(name);
        return FVM_OK;
    }
    if (native == NativeVector3D || vector3d_value(context, receiver))
    {
        present = vector3d_member(name, native == NativeVector3D);
        return FVM_OK;
    }
    if ((native == NativeFont && font_arity(name, true) != FVM_AVM2_NO_METHOD) ||
        (loader_instance(context, FontType, receiver) && (font_property(name) || font_arity(name, false) != FVM_AVM2_NO_METHOD)))
    {
        present = 1;
        return FVM_OK;
    }
    const FVM_AVM2Movie *domain = fvm_avm2_class_domain(context, receiver);
    if (!domain)
    {
        domain = instance_domain(context, receiver);
    }
    const FVM_AVM2Movie &movie = domain ? *domain : script_.movie;
    const size_t lexical = &movie == &script_.movie ? method_.lexical_class : FVM_AVM2_NO_CLASS;
    const size_t klass = class_index(movie, receiver);
    const Instance target = instance(movie, receiver);
    const TraitKey public_key = {movie.public_namespace, name.string, fvm_value_string_size(&name)};
    present = 0;
    FVM_Result result = FVM_OK;
    if (target.storage)
    {
        const bool clip = display_matches(receiver.object, MovieClipType);
        const bool display = loader_instance(context, DisplayObjectType, receiver);
        present = inherited_public_member(movie, target.index, public_key, AnyMember) ||
            (array_receiver(context, receiver) && (array_member_arity(name, native_api_level(script_.movie.swf_version, script_.movie.api_profile)) != FVM_AVM2_NO_METHOD ||
                air51_sequence_arity(context, name, false) != FVM_AVM2_NO_METHOD)) ||
            event_native_member(event_native_receiver(context, receiver), name) ||
            (display && (has_display_property(receiver.object, name, clip, script_.movie.swf_version) || display_arity(receiver.object, name, script_.movie.swf_version) != FVM_AVM2_NO_METHOD));
        if (!present)
        {
            bool own = false;
            result = has_dynamic(target.storage, name, own);
            present = own;
        }
    }
    else if (klass != FVM_AVM2_NO_CLASS)
    {
        present = static_member(movie, klass, lexical, public_key, AnyMember) != 0;
    }
    else if (has_extension_field(context, receiver, name) || has_extension_method(context, receiver.object, name))
    {
        present = 1;
    }
    else if (native != NoNative)
    {
        FVM_Value constant;
        present = read_core_member(context, receiver, name, constant, script_.movie.swf_version, script_.movie.api_profile) == FVM_OK ||
            (native == NativeDate && date_arity(name, true) != FVM_AVM2_NO_METHOD) ||
            ((native == NativePoint || native == NativeBitmapData) &&
                bitmap_arity(native == NativePoint ? PointType : BitmapDataType, name, true) != FVM_AVM2_NO_METHOD) ||
            (native == NativeMatrix3D && matrix3d_arity(name, true) != FVM_AVM2_NO_METHOD) ||
            (native == NativeUtils3D && utils3d_arity(name) != FVM_AVM2_NO_METHOD) ||
            (native == NativeMath && math_member_arity(name) != FVM_AVM2_NO_METHOD) ||
            (native == NativeString && core_name(name, "fromCharCode"));
    }
    else if (regex_pattern(context, receiver))
    {
        FVM_Value ignored;
        present = read_regexp(context, receiver, name, ignored) == FVM_OK || regexp_arity(name) != FVM_AVM2_NO_METHOD;
    }
    else if (const VectorValue *vector = vector_value(context, receiver))
    {
        present = has_vector_member(*vector, name, native_api_level(script_.movie.swf_version, script_.movie.api_profile)) ||
            air51_sequence_arity(context, name, false) != FVM_AVM2_NO_METHOD;
    }
    else if (const ByteArray *bytes = byte_array(context, receiver))
    {
        present = has_byte_array_member(*bytes, name, script_.context);
    }
    else if (fvm_date_calendar::native(context, receiver))
    {
        present = has_date_member(name);
    }
    else if (transform_target(context, receiver))
    {
        present = transform_property(name, script_.movie.swf_version) != 0 ||
            spatial_transform_arity(name, script_.movie.swf_version) != FVM_AVM2_NO_METHOD;
    }
    else if (const FVM_Object *matrix = matrix_value(context, receiver))
    {
        FVM_Value ignored;
        present = read_matrix(*matrix, name, ignored) == FVM_OK || matrix_arity(name) != FVM_AVM2_NO_METHOD;
    }
    else if (array_receiver(context, receiver) && (array_member_arity(name, native_api_level(script_.movie.swf_version, script_.movie.api_profile)) != FVM_AVM2_NO_METHOD ||
                air51_sequence_arity(context, name, false) != FVM_AVM2_NO_METHOD))
    {
        present = 1;
    }
    else if (event_native_member(event_native_receiver(context, receiver), name))
    {
        present = 1;
    }
    else if (loader_instance(context, DisplayObjectType, receiver))
    {
        present = has_display_property(receiver.object, name, display_matches(receiver.object, MovieClipType), script_.movie.swf_version) ||
            display_arity(receiver.object, name, script_.movie.swf_version) != FVM_AVM2_NO_METHOD;
    }
    if (result == FVM_OK && !present && (public_data(*receiver.object) || extension_table_instance(context, receiver.object)))
    {
        const bool sealed_index = target.storage && movie.classes[target.index].sealed &&
            array_instance_fields(receiver.object) && array_index_name(name);
        for (FVM_Object *item = sealed_index ? receiver.object->prototype : receiver.object; item && !present; item = item->prototype)
        {
            result = script_.work.step();
            if (result == FVM_OK)
            {
                result = fvm_object_has_own_bytes(context, item, name.string, fvm_value_string_size(&name), &present);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return result;
}
}
