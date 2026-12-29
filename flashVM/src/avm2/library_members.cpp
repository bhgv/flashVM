/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read and update verified slots in the native Player 9 library values.
 * RU: Читать и обновлять проверенные поля нативных значений библиотеки Player 9.
 */
#include "standard_workers.hpp"
#include "game_input.hpp"
#include "audio_output.hpp"
#include "library_microphone_enhanced.hpp"
#include "player9_services.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "font_description.hpp"
#include "shader_value.hpp"
#include "shader_job.hpp"
#include "shader_filter.hpp"
#include "element_format.hpp"
#include "fte_style_members.hpp"
#include "content_element.hpp"
#include "content_text.h"
#include "xml_settings.hpp"
#include "host_bindings.hpp"
#include "library_host.hpp"
#include "library_cursor.hpp"
#include "library_cursor_data.hpp"
#include "stage_video_objects.hpp"
#include "stage3d_objects.hpp"
#include "caller_api_level.hpp"
#include "library_services.hpp"
#include "display_options.hpp"
#include "library_values.hpp"
#include "library_gc_hint.hpp"
#include "graphics_path_value.hpp"
#include "graphics_data_value.hpp"
#include "domain_memory.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/sampler_state.hpp"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char MenuKey[] = "__avm2_context_menu"; /* Managed display edge outside the public slot set. */

/* EN: Return a sample field, resolving the optional object only while it is alive.
 * RU: Вернуть поле выборки, получая объект только пока он жив. */
FVM_Result read_sample(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    FVM_Object *object_value = receiver.object;
    if (core_name(name, "time"))
    {
        out = load_slot(object_value, LibraryFirst);
    }
    else if (core_name(name, "stack"))
    {
        out = load_slot(object_value, LibrarySecond);
    }
    else if (id != NativeSample && core_name(name, "id"))
    {
        out = load_slot(object_value, LibraryThird);
    }
    else if (id != NativeSample && core_name(name, "size"))
    {
        out = load_slot(object_value, LibraryFourth);
    }
    else if (id == NativeNewObjectSample && core_name(name, "object"))
    {
        const FVM_Value identity = load_slot(object_value, LibraryThird);
        out = object(identity.type == FVM_VALUE_NUMBER && identity.number > 0 ?
            fvm_sampler_object(*object_value->owner, static_cast<uint64_t>(identity.number)) : 0);
    }
    else if (id == NativeNewObjectSample && core_name(name, "type"))
    {
        out = load_slot(object_value, LibraryFifth);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* EN: Read the field of a native name, scope, menu or stack frame.
 * RU: Прочитать поле нативного имени, домена, меню или кадра стека. */
FVM_Result read_value(const FVM_Value &receiver, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id >= NativeSample && id <= NativeDeleteObjectSample)
    {
        return read_sample(receiver, id, name, out);
    }
    const char *const *fields = 0;
    size_t size = 0;
    const char *const namespace_fields[] = {"uri", "prefix"};
    const char *const qname_fields[] = {"uri", "localName"};
    const char *const stack_fields[] = {"name", "file", "line"};
    const char *const menu_fields[] = {"builtInItems", "customItems"};
    const char *const loader_fields[] = {"checkPolicyFile", "applicationDomain", "securityDomain"};
    switch (id)
    {
    case NativeNamespace:
        fields = namespace_fields;
        size = 2;
        break;
    case NativeQName:
        fields = qname_fields;
        size = 2;
        break;
    case NativeStackFrame:
        fields = stack_fields;
        size = 3;
        break;
    case NativeContextMenu:
        fields = menu_fields;
        size = 2;
        break;
    case NativeLoaderContext:
        fields = loader_fields;
        size = 3;
        break;
    case NativeApplicationDomain:
        if (core_name(name, "parentDomain"))
        {
            return read_parent_domain(*receiver.object, out);
        }
        if (core_name(name, "domainMemory") && domain_memory_supported(receiver.object->owner))
        {
            out = domain_memory_value(*receiver.object);
            return FVM_OK;
        }
        break;
    default:
        break;
    }
    for (size_t i = 0; i < size; ++i)
    {
        if (core_name(name, fields[i]))
        {
            out = load_slot(receiver.object, LibraryFirst + i);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN: Coerce and retain one declared field while the receiver stays rooted.
 * RU: Преобразовать и удержать объявленное поле, пока получатель укоренён. */
FVM_Result store(FVM_Object &receiver, unsigned long slot, Type type, const FVM_Value &input)
{
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(receiver.owner, values);
    values[0] = input;
    const FVM_Result result = coerce(receiver.owner, values[0], type);
    if (result == FVM_OK)
    {
        receiver.indexed[slot] = values[0];
    }
    return result;
}
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result read_library_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, FVM_Value &out)
{
    const GlobalNative id = library_value_id(context, receiver);
    const GlobalNative klass = builtin_class_id(context, receiver);
    if ((audio_output_class(id) && audio_output_member(id, true, name)) ||
        (audio_output_class(klass) && audio_output_member(klass, false, name)))
    {
        return read_audio_output(context, receiver, audio_output_class(id) ? id : klass, audio_output_class(id), name, out);
    }
    if ((game_input_class(id) && game_input_member(id, true, name)) ||
        (game_input_class(klass) && game_input_member(klass, false, name)))
    {
        return read_game_input(context, receiver, game_input_class(id) ? id : klass, game_input_class(id), name, out);
    }
    if (standard_worker_class(id) || standard_worker_class(klass))
    {
        return read_standard_worker(context, receiver, standard_worker_class(id) ? id : klass, standard_worker_class(id), name, out);
    }
    if (id == NativeMicrophoneEnhancedOptions)
    {
        return read_enhanced_option(*receiver.object, name, out);
    }
    if (klass == NativeMicrophoneEnhancedMode)
    {
        return read_enhanced_mode(name, out);
    }
    if (stage3d_class(id))
    {
        return read_stage3d(*receiver.object, id, name, out);
    }
    if (klass == NativeContext3DRenderMode)
    {
        return read_stage3d_mode(name, out);
    }
    if (klass == NativeContext3DBufferUsage || stage3d_sampler_class(klass))
    {
        return read_stage3d_versioned_constant(context, klass, name, out);
    }
    if (klass == NativeContext3DProfile)
    {
        const FVM_Result result = read_stage3d_profile(context, name, out);
        if (result == FVM_NOT_FOUND && (core_name(name, "BASELINE") || core_name(name, "BASELINE_CONSTRAINED")) &&
            !caller_api_at_least(context, FVM_AVM2_API_FP11_4))
        {
            return raise_error(context, NativeReferenceError, "Context3DProfile requires FP11.4", FVM_AVM2_SEALED_READ_ERROR);
        }
        return result;
    }
    if (klass == NativeContext3DCompareMode || klass == NativeContext3DClearMask)
    {
        return read_stage3d_depth_constant(klass, name, out);
    }
    if (klass == NativeContext3DStencilAction)
    {
        return read_stage3d_stencil_action(name, out);
    }
    if (klass == NativeContext3DBlendFactor)
    {
        return read_stage3d_blend_factor(name, out);
    }
    if (klass == NativeContext3DTriangleFace)
    {
        return read_stage3d_triangle_face(name, out);
    }
    if (klass == NativeContext3DVertexBufferFormat)
    {
        return read_stage3d_vertex_format(name, out);
    }
    if (klass == NativeContext3DProgramType)
    {
        return read_stage3d_program_type(name, out);
    }
    if (klass == NativeContext3DTextureFormat)
    {
        return read_stage3d_texture_format(context, name, out);
    }
    if (id == NativeStageVideo)
    {
        return read_stage_video(*receiver.object, name, out);
    }
    if (id == NativeMouseCursorData)
    {
        return read_cursor_data(*receiver.object, name, out);
    }
    if (shader_class(id))
    {
        return read_shader_value(context, receiver, id, name, out);
    }
    if (shader_class(klass))
    {
        return read_shader_constant(klass, name, out);
    }
    if (id == NativeFontDescription)
    {
        return read_description(*receiver.object, name, out);
    }
    if (id == NativeFontMetrics)
    {
        return read_font_metrics(*receiver.object, name, out);
    }
    if (id == NativeElementFormat)
    {
        return read_element_format(*receiver.object, name, out);
    }
    if (content_element_constant(klass, name))
    {
        fvm_value_number(&out, FVM_FTE_GRAPHIC_ELEMENT);
        return FVM_OK;
    }
    if (fte_config_class(id))
    {
        return read_fte_config(*receiver.object, id, name, out);
    }
    if (content_element_class(id))
    {
        return read_content_element(*receiver.object, id, name, out);
    }
    if (id == NativeGraphicsPath)
    {
        return read_graphics_path_field(*receiver.object, name, out);
    }
    if (graphics_data_record(id))
    {
        return read_graphics_data_field(*receiver.object, id, name, out);
    }
    if (klass == NativeXml)
    {
        return read_xml_setting(context->xml_settings, name, out);
    }
    if (player9_class(id) || player9_class(klass))
    {
        return read_player9(context, receiver, id == NoNative ? klass : id, name, out);
    }
    if (service_class(id) || service_class(klass))
    {
        return read_service_member(context, receiver, id, klass, name, out);
    }
    if (option_reference_type(id) != AnyType && core_name(name, "constructor"))
    {
        return fvm_object_get(context, receiver.object, "constructor", &out);
    }
    if (id != NoNative)
    {
        return read_value(receiver, id, name, out);
    }
    if (core_name(name, "contextMenu") && loader_instance(context, InteractiveObjectType, receiver))
    {
        FVM_Object *menu = 0;
        private_object(receiver.object, MenuKey, menu);
        out = object(menu);
        return FVM_OK;
    }
    return library_class(klass) ? read_host_member(context, klass, name, out) : FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result write_library_member(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name, const FVM_Value &value)
{
    const GlobalNative id = library_value_id(context, receiver);
    const GlobalNative klass = builtin_class_id(context, receiver);
    if ((audio_output_class(id) && audio_output_member(id, true, name)) ||
        (audio_output_class(klass) && audio_output_member(klass, false, name)))
    {
        return write_audio_output(context, receiver, audio_output_class(id) ? id : klass, audio_output_class(id), name, value);
    }
    if ((game_input_class(id) && game_input_member(id, true, name)) ||
        (game_input_class(klass) && game_input_member(klass, false, name)))
    {
        return write_game_input(context, receiver, game_input_class(id) ? id : klass, game_input_class(id), name, value);
    }
    if (standard_worker_class(id) || standard_worker_class(klass))
    {
        return raise_error(context, NativeReferenceError, "Worker traits are sealed",
            standard_worker_admitted(context, standard_worker_class(id) ? id : klass) && standard_worker_member(standard_worker_class(id) ? id : klass, standard_worker_class(id), name) ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    if (klass == NativeMouse)
    {
        const FVM_Result cursor = write_cursor_member(context, name, value);
        if (cursor != FVM_NOT_FOUND)
        {
            return cursor;
        }
    }
    if (klass == NativeMultitouch && core_name(name, "inputMode"))
    {
        return write_multitouch_mode(context, value);
    }
    if (id == NativeMicrophoneEnhancedOptions)
    {
        return write_enhanced_option(*receiver.object, name, value);
    }
    if (stage3d_class(id))
    {
        return write_stage3d(*receiver.object, id, name, value);
    }
    if (stage3d_versioned_constant_class(klass) || klass == NativeContext3DRenderMode || klass == NativeContext3DTextureFormat ||
        klass == NativeContext3DProgramType || klass == NativeContext3DVertexBufferFormat || klass == NativeContext3DTriangleFace ||
        klass == NativeContext3DCompareMode || klass == NativeContext3DClearMask || klass == NativeContext3DBlendFactor || klass == NativeContext3DStencilAction)
    {
        FVM_Value ignored;
        const FVM_Result result = stage3d_versioned_constant_class(klass) ? read_stage3d_versioned_constant(context, klass, name, ignored) :
            klass == NativeContext3DRenderMode ?
            read_stage3d_mode(name, ignored) : klass == NativeContext3DProgramType ?
            read_stage3d_program_type(name, ignored) : klass == NativeContext3DVertexBufferFormat ?
            read_stage3d_vertex_format(name, ignored) : klass == NativeContext3DTriangleFace ?
            read_stage3d_triangle_face(name, ignored) : klass == NativeContext3DBlendFactor ?
            read_stage3d_blend_factor(name, ignored) : klass == NativeContext3DStencilAction ?
            read_stage3d_stencil_action(name, ignored) : klass == NativeContext3DCompareMode || klass == NativeContext3DClearMask ?
            read_stage3d_depth_constant(klass, name, ignored) : read_stage3d_texture_format(context, name, ignored);
        if (result == FVM_NOT_FOUND && klass == NativeContext3DTextureFormat &&
            (core_name(name, "COMPRESSED_ALPHA") || core_name(name, "RGBA_HALF_FLOAT")))
        {
            return raise_error(context, NativeReferenceError, "Texture format unavailable at this API level",
                FVM_AVM2_SEALED_WRITE_ERROR);
        }
        if (stage3d_versioned_constant_class(klass) && result == FVM_NOT_FOUND)
        {
            return raise_error(context, NativeReferenceError, "Versioned Context3D constant unavailable", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        return result == FVM_OK ?
            raise_error(context, NativeReferenceError, "Context3D constant is read-only", FVM_AVM2_READ_ONLY_ERROR) : result;
    }
    if (id == NativeStageVideo)
    {
        return write_stage_video(*receiver.object, name, value);
    }
    if (id == NativeMouseCursorData)
    {
        return write_cursor_data(*receiver.object, name, value);
    }
    if (shader_class(id))
    {
        return write_shader_value(context, receiver, id, name, value);
    }
    if (id == NativeFontDescription)
    {
        return write_description(*receiver.object, name, value);
    }
    if (id == NativeFontMetrics)
    {
        return write_font_metrics(*receiver.object, name, value);
    }
    if (id == NativeElementFormat)
    {
        return write_element_format(*receiver.object, name, value);
    }
    if (fte_config_class(id))
    {
        return write_fte_config(*receiver.object, id, name, value);
    }
    if (content_element_class(id))
    {
        return write_content_element(*receiver.object, id, name, value);
    }
    if (id == NativeGraphicsPath)
    {
        return write_graphics_path_field(*receiver.object, name, value);
    }
    if (graphics_data_record(id))
    {
        return write_graphics_data_field(*receiver.object, id, name, value);
    }
    if (klass == NativeXml)
    {
        return write_xml_setting(context, name, value);
    }
    if (((klass == NativeCamera || klass == NativeMicrophone) && core_name(name, "permissionStatus")) ||
        service_class(id) || klass == NativeIME || klass == NativeSoundMixer || klass == NativeSharedObject ||
        klass == NativeNetConnection || klass == NativeExternalInterface || klass == NativeSecurity)
    {
        return write_service_member(context, receiver, id == NoNative ? klass : id, name, value);
    }
    if (id == NativeApplicationDomain && core_name(name, "domainMemory") && domain_memory_supported(context))
    {
        return set_domain_memory(*receiver.object, value);
    }
    if (id == NativeLoaderContext)
    {
        if (core_name(name, "applicationDomain"))
        {
            return store(*receiver.object, LibrarySecond, ApplicationDomainType, value);
        }
        if (core_name(name, "securityDomain"))
        {
            return store(*receiver.object, LibraryThird, SecurityDomainType, value);
        }
        if (core_name(name, "checkPolicyFile"))
        {
            return store(*receiver.object, LibraryFirst, BooleanType, value);
        }
    }
    if (id == NativeContextMenu)
    {
        if (core_name(name, "builtInItems"))
        {
            return store(*receiver.object, LibraryFirst, ContextMenuBuiltInItemsType, value);
        }
        if (core_name(name, "customItems"))
        {
            return store(*receiver.object, LibrarySecond, ArrayType, value);
        }
    }
    if (core_name(name, "contextMenu") && loader_instance(context, InteractiveObjectType, receiver))
    {
        FVM_Value attached = value;
        const FVM_Result result = coerce(context, attached, ContextMenuType);
        if (result == FVM_OK)
        {
            receiver.object->properties[MenuKey] = attached;
        }
        return result;
    }
    if (builtin_class_id(context, receiver) == NativeSystem && core_name(name, "useCodePage"))
    {
        FVM_Value enabled = value;
        const FVM_Result result = coerce(context, enabled, BooleanType);
        if (result == FVM_OK)
        {
            context->avm2_use_code_page = enabled.boolean != 0;
        }
        return result;
    }
    const FVM_Result player9 = write_player9(context, receiver, name, value);
    if (player9 != FVM_NOT_FOUND)
    {
        return player9;
    }
    FVM_Value ignored;
    return read_library_member(context, receiver, name, ignored) == FVM_OK ?
        raise_error(context, NativeReferenceError, "Cannot write read-only library property", FVM_AVM2_READ_ONLY_ERROR) :
        FVM_NOT_FOUND;
}
}
