/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep Object reflection consistent with the separate AVM2 dynamic property table.
 * RU: Согласовывать рефлексию Object с отдельной таблицей динамических свойств AVM2.
 */
#include "extension_info.hpp"
#include "standard_workers.hpp"
#include "game_input.hpp"
#include "audio_output.hpp"
#include "library_microphone_enhanced.hpp"
#include "library_connections.hpp"
#include "library_gc_hint.hpp"
#include "stage_video_objects.hpp"
#include "stage3d_objects.hpp"
#include "stage.hpp"
#include "socket.hpp"
#include "fte_line_display.hpp"
#include "object_properties.hpp"
#include "activation.hpp"
#include "array_instance.hpp"
#include "byte_array.hpp"
#include "bound_method.hpp"
#include "core_members.hpp"
#include "font_description.hpp"
#include "shader_value.hpp"
#include "element_format.hpp"
#include "fte_style_members.hpp"
#include "content_element.hpp"
#include "content_text.h"
#include "display_transform.hpp"
#include "graphics.hpp"
#include "display_list.hpp"
#include "text_field.hpp"
#include "graphics_path_value.hpp"
#include "timeline_scenes.hpp"
#include "caller_api_level.hpp"
#include "air_permissions.hpp"
#include "graphics_data_value.hpp"
#include "display_spatial.hpp"
#include "transform_spatial.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader.hpp"
#include "external_classes.hpp"
#include "native_prototypes.hpp"
#include "display_options.hpp"
#include "native_library.hpp"
#include "library_values.hpp"
#include "library_files.hpp"
#include "library_sound_extract.hpp"
#include "builtin_version.hpp"
#include "flashvm/property.h"

namespace fvm_avm2
{


/* EN/RU: See object_properties.hpp. / См. object_properties.hpp. */
size_t object_property_arity(const FVM_Value &name)
{
    if (core_name(name, "setPropertyIsEnumerable"))
    {
        return 2U;
    }
    return core_name(name, "hasOwnProperty") || core_name(name, "propertyIsEnumerable") ||
        core_name(name, "isPrototypeOf") ? 1U : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See object_properties.hpp. / См. object_properties.hpp. */
FVM_Result read_object_property(Script &script, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    const size_t arity = object_property_arity(name);
    if (arity == FVM_AVM2_NO_METHOD || receiver.type != FVM_VALUE_OBJECT || !receiver.object)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_AVM2Movie *domain = instance_domain(script.context, receiver);
    const Instance target = domain ? instance(*domain, receiver) : Instance();
    const bool array = receiver.object->resource_kind == FVM_RESOURCE_ARRAY;
    const GlobalNative id = builtin_class_id(script.context, receiver);
    const bool static_option = stage3d_versioned_constant_class(id) || ((swf10_option_class(id) || id == NativeContext3DTextureFormat) &&
        native_version_allowed(id, script.movie.swf_version, script.movie.api_profile));
    const GlobalNative library = library_value_id(script.context, receiver);
    if (library != NativeExtensionInfo && id != NativeByteArray && id != NativePermissionStatus && id != NativePermissionEvent && !air_permission_event_value(receiver) && id != NativeCamera && !audio_output_class(id) && !audio_output_class(library) && !game_input_class(id) && !game_input_class(library) && !standard_worker_class(id) && !standard_worker_class(library) && !target.storage && !array && !byte_array(script.context, receiver) && id != NativeFontType && id != NativeEvent && !static_option && !graphics_data_object(library) &&
        !fte_style_class(library) && !fte_config_class(id) && !content_element_class(library) && !content_element_class(id) && library != NativeFileReference && library != NativeStageVideo && !stage3d_class(library) &&
        library != NativeMicrophone && library != NativeMicrophoneEnhancedOptions && library != NativeSocket &&
        library != NativeNetStream && id != NativeSystem &&
        id != NativeMicrophone && id != NativeMicrophoneEnhancedMode && !shader_class(library) && !native_data_object(script.context, receiver.object) &&
        !transform_target(script.context, receiver) && !graphics_owner(script.context, receiver) && !loader_instance(script.context, DisplayObjectType, receiver))
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result existing = read_dynamic(target.storage && !array ? target.storage : receiver.object, name, out);
    if (existing != FVM_NOT_FOUND)
    {
        return existing;
    }
    FVM_Value unbound;
    fvm_value_undefined(&unbound);
    return bind_core_method(script, unbound, name, arity, out, NativeObject);
}


/* [GC:] EN/RU: See object_properties.hpp. / См. object_properties.hpp. */
FVM_Result ObjectPropertyOperation::call(const FVM_Value &receiver, const FVM_Value &name, size_t count,
                                         const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t arity = object_property_arity(name);
    if (core_name(name, "isPrototypeOf") && count <= arity)
    {
        FVM_Value candidate;
        fvm_value_undefined(&candidate);
        return object_is_prototype(frame_.script_, receiver, count ? args[0] : candidate, out);
    }
    if (count != arity)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Object property arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool write = arity == 2U;
    FVM_Value key = args[0];
    FVM_Result result = frame_.coerce_operand(key, StringType, FVM_AVM2_NO_CLASS, true);
    if (result != FVM_OK)
    {
        return result;
    }
    if (air_permission_member(builtin_class_id(context, receiver), receiver, key))
    {
        const bool present = air_permissions_admitted(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return present ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate an unavailable permission trait", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, present && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (library_value_id(context, receiver) == NativeFileReference && file_load_member(key))
    {
        const bool fixed = file_load_supported(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing FileReference member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (library_value_id(context, receiver) == NativeSound && sound_extract_member(key))
    {
        const bool fixed = sound_extract_supported(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing Sound member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    /* EN: Graphics has sealed, non-enumerable native methods.
     * RU: Graphics имеет фиксированные неперечисляемые нативные методы. */
    if (graphics_owner(context, receiver))
    {
        const bool fixed = graphics_arity(key, frame_.script_.movie.swf_version) != FVM_AVM2_NO_METHOD;
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing Graphics member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    const GlobalNative graphic_data = library_value_id(context, receiver);
    /* EN: StageVideo members are fixed and non-enumerable.
     * RU: Члены StageVideo фиксированные и неперечисляемые. */
    if (enhanced_microphone_trait(graphic_data, builtin_class_id(context, receiver), key))
    {
        const bool fixed = enhanced_microphone_admitted(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate an unavailable microphone member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (system_gc_hint_trait(builtin_class_id(context, receiver), key))
    {
        const bool fixed = system_gc_hint_admitted(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate an unavailable System member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (graphic_data == NativeNetStream && core_name(key, "dispose"))
    {
        const bool fixed = net_stream_dispose_admitted(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate an unavailable NetStream member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (graphic_data == NativeSocket)
    {
        const bool fixed = socket_member(*receiver.object, key);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate an unavailable Socket member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    const GlobalNative game_class = builtin_class_id(context, receiver);
    if (graphic_data == NativeExtensionInfo && extension_info_member(key))
    {
        if (write)
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        fvm_value_boolean(&out, extension_info_admitted(context) && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if ((audio_output_class(graphic_data) && audio_output_member(graphic_data, true, key)) ||
        (audio_output_class(game_class) && audio_output_member(game_class, false, key)))
    {
        const bool fixed = audio_output_admitted(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError, "Missing audio output member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if ((game_input_class(graphic_data) && game_input_member(graphic_data, true, key)) ||
        (game_input_class(game_class) && game_input_member(game_class, false, key)))
    {
        const bool fixed = game_input_admitted(context);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError, "Missing GameInput member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (standard_worker_class(graphic_data) || standard_worker_class(builtin_class_id(context, receiver)))
    {
        const bool instance = standard_worker_class(graphic_data);
        const bool fixed = standard_worker_admitted(context, instance ? graphic_data : builtin_class_id(context, receiver)) && standard_worker_member(instance ? graphic_data : builtin_class_id(context, receiver), instance, key);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError, "Missing Worker member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (stage3d_class(graphic_data) || graphic_data == NativeStageVideo)
    {
        const bool fixed = stage3d_class(graphic_data) ? stage3d_member(graphic_data, key, context) : stage_video_member(context, key);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing Stage3D or StageVideo member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (shader_class(graphic_data) && shader_fixed(graphic_data, key))
    {
        if (write)
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        fvm_value_boolean(&out, core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (fte_style_class(graphic_data))
    {
        const bool fixed = fte_style_member(graphic_data, key);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing FTE style member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    const GlobalNative content_class = builtin_class_id(context, receiver);
    if (content_element_class(graphic_data) || content_element_class(content_class))
    {
        const bool fixed = content_element_property(graphic_data, key) ||
            content_element_arity(graphic_data, key) != FVM_AVM2_NO_METHOD ||
            content_element_constant(content_class, key);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing content member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (graphics_data_object(graphic_data))
    {
        const bool fixed = graphic_data == NativeGraphicsPath ?
            graphics_path_property(key) || graphics_path_arity(key, context) != FVM_AVM2_NO_METHOD :
            graphics_data_property(graphic_data, key);
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing graphics data member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    if (transform_target(context, receiver))
    {
        const unsigned int version = frame_.script_.movie.swf_version;
        const bool fixed = transform_property(key, version) ||
            spatial_transform_arity(key, version) != FVM_AVM2_NO_METHOD;
        if (write)
        {
            fvm_value_undefined(&out);
            return fixed ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing Transform member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, fixed && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    FVM_Object *object = receiver.type == FVM_VALUE_OBJECT ? receiver.object : 0;
    const FVM_AVM2Movie *domain = instance_domain(context, receiver);
    const Instance target = domain ? instance(*domain, receiver) : Instance();
    const bool array = object && object->resource_kind == FVM_RESOURCE_ARRAY;
    const bool sealed = target.storage && domain->classes[target.index].sealed;
    const bool index = array && array_index_name(key);
    FVM_Object *storage = target.storage && !array ? target.storage : object;
    /* EN: Graphics and FTE constants are own fixed, non-enumerable traits.
     * RU: Константы Graphics и FTE — собственные фиксированные неперечисляемые трейты. */
    const GlobalNative id = builtin_class_id(context, receiver);
    FVM_Value option;
    const ByteArray *bytes = byte_array(context, receiver);
    const bool factory = id == NativeByteArray && binary_text_member(key, true);
    if (factory || (bytes && (binary_text_member(key, false) || byte_array_compression_member(key) ||
        byte_array_atomic_member(key) || byte_array_shareable_member(key))))
    {
        const bool present = factory ? binary_text_arity(context, key, true) != FVM_AVM2_NO_METHOD :
            byte_array_shareable_member(key) ? byte_array_shareable_admitted(context) :
            byte_array_arity(key, context) != FVM_AVM2_NO_METHOD;
        if (write)
        {
            fvm_value_undefined(&out);
            return present ? FVM_OK : raise_error(context, NativeReferenceError,
                "Cannot enumerate a missing ByteArray member", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        fvm_value_boolean(&out, present && core_name(name, "hasOwnProperty"));
        return FVM_OK;
    }
    const bool static_option = swf10_option_class(id) && native_version_allowed(id, frame_.script_.movie.swf_version, frame_.script_.movie.api_profile) &&
        read_option_constant(id, key, option, caller_api_level(context, frame_.script_.movie.swf_version)) == FVM_OK;
    const bool texture_option = id == NativeContext3DTextureFormat &&
        read_stage3d_texture_format(context, key, option) == FVM_OK;
    bool fixed = stage_scale_property(object, key, frame_.script_.movie.swf_version) ||
        (id == NativeEvent && read_core_member(context, receiver, key, option, frame_.script_.movie.swf_version,
            frame_.script_.movie.api_profile) == FVM_OK) ||
        (id == NativeFontType && text_constant(context, id, key, option) == FVM_OK) ||
        static_option || texture_option || (stage3d_versioned_constant_class(id) && read_stage3d_versioned_constant(context, id, key, option) == FVM_OK) || (id == NativeTextLine && core_name(key, "MAX_LINE_WIDTH")) ||
        fte_line_property(object, key) || (array && core_name(key, "length")) ||
        (loader_instance(context, DisplayObjectType, receiver) &&
         (spatial_display_property(key, frame_.script_.movie.swf_version) ||
          movieclip_playing_property(object, key, frame_.script_.movie.swf_version) ||
          (core_name(key, "stopAllMovieClips") &&
           display_arity(object, key, frame_.script_.movie.swf_version) != FVM_AVM2_NO_METHOD)));
    if (target.storage)
    {
        const TraitKey trait = {domain->public_namespace, key.string, fvm_value_string_size(&key)};
        fixed = fixed || inherited_public_member(*domain, target.index, trait, AnyMember);
    }
    int own = 0;
    if (storage && !fixed && !(sealed && index))
    {
        result = fvm_object_has_own_bytes(context, storage, key.string, fvm_value_string_size(&key), &own);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (write)
    {
        fvm_value_undefined(&out);
        if (sealed && !fixed && !own)
        {
            return raise_error(context, NativeReferenceError, "Cannot enumerate a missing sealed property",
                FVM_AVM2_SEALED_WRITE_ERROR);
        }
        if (!own || fixed || index)
        {
            return FVM_OK;
        }
        FVM_Value enabled = args[1];
        result = frame_.coerce_operand(enabled, BooleanType, FVM_AVM2_NO_CLASS);
        return result == FVM_OK ? fvm_object_set_property_flags_bytes(context, storage, key.string,
            fvm_value_string_size(&key), enabled.boolean ? 0U : FVM_PROPERTY_DONT_ENUM,
            enabled.boolean ? FVM_PROPERTY_DONT_ENUM : 0U) : result;
    }
    if (core_name(name, "hasOwnProperty"))
    {
        fvm_value_boolean(&out, fixed || own);
        return FVM_OK;
    }
    unsigned int flags = 0;
    if (own)
    {
        result = fvm_object_property_flags_bytes(context, storage, key.string, fvm_value_string_size(&key), &flags);
    }
    fvm_value_boolean(&out, own && !(flags & FVM_PROPERTY_DONT_ENUM));
    return result;
}
}
