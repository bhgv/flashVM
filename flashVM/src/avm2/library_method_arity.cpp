/* Copyright (c) 2026 bhgv
 * EN: Native-library method metadata, shared by direct and bound AS3 calls.
 * RU: Метаданные методов нативной библиотеки для прямых и связанных вызовов AS3.
 */
#include "extension_info.hpp"
#include "standard_workers.hpp"
#include "game_input.hpp"
#include "native_library.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "font_description.hpp"
#include "shader_filter.hpp"
#include "shader_job.hpp"
#include "fte_style_members.hpp"
#include "content_element.hpp"
#include "xml_settings.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "library_host.hpp"
#include "stage_video_objects.hpp"
#include "stage3d_objects.hpp"
#include "library_services.hpp"
#include "library_gc_hint.hpp"
#include "graphics_path_value.hpp"
#include "player9_services.hpp"

namespace fvm_avm2
{


/* EN/RU: See native_library.hpp. / См. native_library.hpp. */
size_t library_method_arity(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name)
{
    const GlobalNative id = library_value_id(context, receiver);
    if (id == NativeExtensionInfo && core_name(name, "load") && extension_info_admitted(context))
    {
        return 0;
    }
    if (id == NativeExtensionContext && core_name(name, "dispose") && air_permissions_admitted(context))
    {
        return 0;
    }
    if (game_input_class(id))
    {
        return game_input_arity(context, id, true, name);
    }
    if (standard_worker_class(id))
    {
        return standard_worker_arity(id, name);
    }
    if (stage3d_class(id))
    {
        return stage3d_arity(id, name, context);
    }
    if (id == NativeStageVideo && stage_video_method(context, name))
    {
        return 1;
    }
    if (id == NativeShaderFilter)
    {
        return shader_filter_arity(name);
    }
    if (id == NativeShaderJob)
    {
        return shader_job_arity(name);
    }
    if (fte_style_class(id))
    {
        return fte_style_arity(id, name);
    }
    if (content_element_class(id))
    {
        return content_element_arity(id, name);
    }
    if (id == NativeGraphicsPath)
    {
        return graphics_path_arity(name, context);
    }
    if (id == NativeNamespace || id == NativeQName)
    {
        return core_name(name, "toString") || core_name(name, "valueOf") ? 0 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeStackFrame)
    {
        return core_name(name, "toString") ? 0 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeContextMenu)
    {
        return core_name(name, "clone") || core_name(name, "hideBuiltInItems") ? 0 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeApplicationDomain)
    {
        return core_name(name, "getDefinition") || core_name(name, "hasDefinition") ? 1 : FVM_AVM2_NO_METHOD;
    }
    const GlobalNative klass = builtin_class_id(context, receiver);
    if (klass == NativeExtensionContext && air_permissions_admitted(context))
    {
        const FVM_AVM2Movie *caller = fvm_avm2_domain_plan(context->avm2_calling_movie);
        if (caller->swf_version >= fvm_air::Air50Header && core_name(name, "getExtensionInfo"))
        {
            return 1;
        }
        if (core_name(name, "createExtensionContext") ||
            (caller->swf_version >= fvm_air::Air50Header && core_name(name, "loadExtension")))
        {
            return 2;
        }
        return FVM_AVM2_NO_METHOD;
    }
    if (game_input_class(klass))
    {
        return game_input_arity(context, klass, false, name);
    }
    if (system_gc_hint_trait(klass, name))
    {
        return system_gc_hint_admitted(context) ? 0 : FVM_AVM2_NO_METHOD;
    }
    if (klass == NativeTextJustifier && core_name(name, "getJustifierForLocale"))
    {
        return 1;
    }
    if (klass == NativeFontDescription)
    {
        return core_name(name, "isFontCompatible") ? DescriptionStyleCount : FVM_AVM2_NO_METHOD;
    }
    if (klass == NativeXml)
    {
        return xml_settings_arity(name);
    }
    if (player9_class(id) || player9_class(klass))
    {
        return player9_arity(id == NoNative ? klass : id, id != NoNative, name);
    }
    return service_class(id) || service_class(klass) ?
        service_method_arity(context, receiver, id, klass, name) : host_method_arity(klass, name);
}
}
