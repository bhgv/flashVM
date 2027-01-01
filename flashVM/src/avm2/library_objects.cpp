/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct and operate on Player 9 names, menus and diagnostic values.
 * RU: Создавать имена, меню и значения диагностики Player 9 и выполнять их операции.
 */
#include "fre_status.hpp"
#include "extension_info.hpp"
#include "standard_workers.hpp"
#include "game_input.hpp"
#include "audio_output.hpp"
#include "library_microphone_enhanced.hpp"
#include "fte_line_display.hpp"
#include "activation.hpp"
#include "player9_services.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "font_description.hpp"
#include "shader_value.hpp"
#include "shader_job.hpp"
#include "shader_filter.hpp"
#include "element_format.hpp"
#include "content_element.hpp"
#include "fte_config.hpp"
#include "content_text.h"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "library_cursor_data.hpp"
#include "stage_video_objects.hpp"
#include "stage3d_objects.hpp"
#include "library_services.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/sampler_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/array_generic.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const int CannotConstruct = 2012; /* The class has no public construction path. */

const char *const MenuFlags[] = {
    "forwardAndBack", "loop", "play", "print", "quality", "rewind", "save", "zoom"
}; /* ContextMenuBuiltInItems fields that the menu can disable together. */


/* [GC:] EN: Initialize a dynamic menu and its independent default child values.
 * RU: Заполнить меню независимыми значениями дочерних полей. */
FVM_Result make_menu(FVM_Context *context, FVM_Value &out)
{
    FVM_Result result = new_library_value(context, NativeContextMenu, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *menu = out.object;
    FVM_ObjectRootScope root(context, menu);
    FVM_Value built_in;
    result = construct_record(context, NativeContextMenuBuiltInItems, 0, 0, built_in);
    if (result == FVM_OK)
    {
        menu->indexed[LibraryFirst] = built_in;
        FVM_Object *items = 0;
        result = fvm_array_create_like(context, 0, 0, &items, true);
        if (result == FVM_OK)
        {
            menu->indexed[LibrarySecond] = object(items);
        }
    }
    return result;
}


/* [GC:] EN: Clone a menu and the native items assigned to its Array.
 * RU: Скопировать меню и нативные элементы его массива. */
FVM_Result copy_menu(FVM_Object &source, FVM_Value &out)
{
    FVM_Context *context = source.owner;
    FVM_Result result = new_library_value(context, NativeContextMenu, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *copy = out.object;
    FVM_ObjectRootScope root(context, copy);
    FVM_Object *built_in = load_object(&source, LibraryFirst);
    FVM_Value cloned = object(0);
    if (built_in)
    {
        result = clone_record(*built_in, 0, cloned);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    copy->indexed[LibraryFirst] = cloned;
    FVM_Object *items = load_object(&source, LibrarySecond);
    copy->indexed[LibrarySecond] = object(0);
    if (!items)
    {
        return FVM_OK;
    }
    long length = 0;
    result = fvm_array_legacy_length(context, items, &length);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *list = 0;
    result = fvm_array_create_like(context, items, static_cast<unsigned long>(length), &list, true);
    if (result != FVM_OK)
    {
        return result;
    }
    copy->indexed[LibrarySecond] = object(list);
    for (Slots::const_iterator i = items->indexed.begin(); result == FVM_OK && i != items->indexed.end(); ++i)
    {
        if (record_value_id(context, i->second) == NativeContextMenuItem)
        {
            result = clone_record(*i->second.object, 0, cloned);
            if (result == FVM_OK)
            {
                list->indexed[i->first] = cloned;
            }
        }
        else
        {
            list->indexed[i->first] = i->second;
        }
    }
    return result;
}


/* EN: Read a counted native name, with null standing for a wildcard QName URI.
 * RU: Прочитать нативное имя с длиной. Null означает пространство QName с подстановкой. */
FVM_Result format_name(FVM_Context *context, FVM_Object &value, GlobalNative id, FVM_Value &out)
{
    const FVM_Value uri = load_slot(&value, LibraryFirst);
    if (id == NativeNamespace)
    {
        out = uri;
        return FVM_OK;
    }
    const FVM_Value local = load_slot(&value, LibrarySecond);
    if (uri.type == FVM_VALUE_STRING && !fvm_value_string_size(&uri))
    {
        out = local;
        return FVM_OK;
    }
    const bool any = uri.type == FVM_VALUE_NULL;
    const size_t first = any ? 1 : fvm_value_string_size(&uri);
    const size_t last = fvm_value_string_size(&local);
    if (last > static_cast<size_t>(-1) - first - 2)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<char> bytes(first + 2 + last);
    std::memcpy(bytes.begin(), any ? "*" : uri.string, first);
    std::memcpy(bytes.begin() + first, "::", 2);
    std::memcpy(bytes.begin() + first + 2, local.string, last);
    return fvm_native_result(context, fvm_value_string_bytes(&out, bytes.begin(), bytes.size()), &out);
}


/* [GC:] EN: Publish the display label of a copied profiler frame.
 * RU: Опубликовать строковую подпись скопированного кадра профилирования. */
FVM_Result stack_string(FVM_Object &frame, FVM_Value &out)
{
    const FVM_Value name = load_slot(&frame, LibraryFirst);
    const char *label = name.type == FVM_VALUE_STRING ? name.string : "null";
    const size_t length = name.type == FVM_VALUE_STRING ? fvm_value_string_size(&name) : 4;
    fvm_detail::vector<char> text(length + 2);
    std::memcpy(text.begin(), label, length);
    text[length] = '(';
    text[length + 1] = ')';
    return fvm_native_result(frame.owner, fvm_value_string_bytes(&out, text.begin(), text.size()), &out);
}
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    if (audio_output_class(id))
    {
        return construct_audio_output(context, id, count, out);
    }
    if (game_input_class(id))
    {
        return construct_game_input(context, id, count, out);
    }
    if (standard_sync_class(id))
    {
        return construct_standard_sync(context, id, count, args, out);
    }
    if (standard_worker_class(id))
    {
        return raise_error(context, NativeArgumentError, "Worker classes cannot be instantiated directly", 1112);
    }
    if (id == NativeMicrophoneEnhancedOptions)
    {
        return construct_enhanced_options(context, count, out);
    }
    if (stage3d_versioned_constant_class(id) || id == NativeContext3DProgramType || id == NativeContext3DVertexBufferFormat || id == NativeContext3DTriangleFace || id == NativeContext3DCompareMode || id == NativeContext3DClearMask || id == NativeContext3DBlendFactor || id == NativeContext3DStencilAction)
    {
        return raise_error(context, NativeArgumentError, "Context3D constants class cannot be instantiated", 1112);
    }
    if (id == NativeProgram3D)
    {
        return raise_error(context, NativeArgumentError, "Programs are allocated by Context3D", 1112);
    }
    if (id == NativeRectangleTexture || (id >= NativeTextureBase && id <= NativeContext3DTextureFormat))
    {
        return raise_error(context, NativeArgumentError, "Textures are allocated by Context3D", 1112);
    }
    if (id == NativeVertexBuffer3D || id == NativeIndexBuffer3D)
    {
        return raise_error(context, NativeArgumentError, "Geometry buffers are allocated by Context3D", 1112);
    }
    if (id == NativeStage3D || id == NativeContext3D || id == NativeContext3DRenderMode)
    {
        return raise_error(context, NativeArgumentError, "Stage3D and Context3D are allocated by the Stage", 1112);
    }
    if (id == NativeStageVideo)
    {
        return raise_error(context, NativeArgumentError, "StageVideo is allocated by Stage", 1112);
    }
    if (id == NativeMouseCursorData)
    {
        return construct_cursor_data(context, count, out);
    }
    if (shader_class(id))
    {
        return construct_shader_value(context, id, count, args, out);
    }
    if (player9_class(id))
    {
        return Player9Operation(frame_).construct(id, count, args, out);
    }
    if (service_class(id))
    {
        return ServiceOperation(frame_).construct(id, count, args, out);
    }
    if (id == NativeContextMenu && !count)
    {
        return make_menu(context, out);
    }
    if (id == NativeApplicationDomain || id == NativeLoaderContext)
    {
        return construct_domain(id, count, args, out);
    }
    if (id == NativeNamespace || id == NativeQName)
    {
        if (count > 2)
        {
            return raise_error(context, NativeArgumentError, "Name construction expects at most two arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        fvm_detail::vector<FVM_Value> values(2);
        FVM_ValueVectorRootScope roots(context, values);
        fvm_value_string(&values[0], "");
        fvm_value_string(&values[1], "");
        if (count == 1 && library_value_id(context, args[0]) == id)
        {
            out = args[0];
            return FVM_OK;
        }
        FVM_Result result = FVM_OK;
        if (id == NativeNamespace)
        {
            if (count)
            {
                const FVM_Value &last = args[count - 1];
                const GlobalNative source = library_value_id(context, last);
                values[0] = source == NativeNamespace || source == NativeQName ? load_slot(last.object, LibraryFirst) : last;
                result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
                if (fvm_value_string_size(&values[0]))
                {
                    if (count == 2 && args[0].type != FVM_VALUE_UNDEFINED && result == FVM_OK)
                    {
                        values[1] = args[0];
                        result = frame_.coerce_operand(values[1], StringType, FVM_AVM2_NO_CLASS, true);
                    }
                    else
                    {
                        fvm_value_undefined(&values[1]);
                    }
                }
                else if (count == 2 && args[0].type != FVM_VALUE_UNDEFINED && args[0].type != FVM_VALUE_NULL &&
                         (args[0].type != FVM_VALUE_STRING || fvm_value_string_size(args)))
                {
                    return raise_error(context, NativeTypeError, "A namespace prefix requires a URI", 1098);
                }
            }
        }
        else if (count)
        {
            const FVM_Value &last = args[count - 1];
            values[1] = library_value_id(context, last) == NativeQName ? load_slot(last.object, LibrarySecond) : last;
            result = frame_.coerce_operand(values[1], StringType, FVM_AVM2_NO_CLASS, true);
            if (result == FVM_OK && count == 2)
            {
                values[0] = library_value_id(context, args[0]) == NativeNamespace ? load_slot(args[0].object, LibraryFirst) : args[0];
                if (values[0].type != FVM_VALUE_NULL && values[0].type != FVM_VALUE_UNDEFINED)
                {
                    result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
                }
                else if (values[0].type == FVM_VALUE_UNDEFINED)
                {
                    fvm_value_string(&values[0], "");
                }
            }
            else if (result == FVM_OK)
            {
                values[0] = core_name(values[1], "*") ? object(0) : frame_.default_xml_uri();
                result = fvm_native_result(context, FVM_OK, &values[0]);
            }
        }
        if (result == FVM_OK)
        {
            result = new_library_value(context, id, out);
        }
        if (result == FVM_OK)
        {
            out.object->indexed[LibraryFirst] = values[0];
            out.object->indexed[LibrarySecond] = values[1];
            if (id == NativeQName && count == 2 && library_value_id(context, args[0]) == NativeNamespace &&
                load_object(args[0].object, LibraryFourth))
            {
                out.object->indexed[LibraryFourth] = args[0];
            }
        }
        return result;
    }
    if (id >= NativeStackFrame && id <= NativeDeleteObjectSample && !count)
    {
        const FVM_Result result = new_library_value(context, id, out);
        if (result == FVM_OK)
        {
            FVM_Value first;
            default_value(id == NativeStackFrame ? StringType : NumberType, first);
            out.object->indexed[LibraryFirst] = first;
            out.object->indexed[LibrarySecond] = object(0);
            out.object->indexed[LibraryThird] = id == NativeStackFrame ? number(0) : first;
            out.object->indexed[LibraryFourth] = first;
        }
        return result;
    }
    return raise_error(context, NativeArgumentError, "Cannot instantiate this library class", CannotConstruct);
}


#include "extension_method.inc"


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::call(const FVM_Value &receiver, const FVM_Value &name, size_t count,
                                  const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const GlobalNative id = library_value_id(context, receiver);
    const GlobalNative klass = builtin_class_id(context, receiver);
    if (klass == NativeExtensionContext || id == NativeExtensionContext || id == NativeExtensionInfo)
    {
        return extension_method(context, receiver, klass, id, name, count, args, out);
    }
    if ((game_input_class(id) && game_input_member(id, true, name)) ||
        (game_input_class(klass) && game_input_member(klass, false, name)))
    {
        return call_game_input(context, receiver, game_input_class(id) ? id : klass, game_input_class(id), name, count, args, out);
    }
    if (standard_worker_class(id) && standard_worker_arity(id, name) != FVM_AVM2_NO_METHOD)
    {
        return call_standard_worker(frame_.script_, receiver, id, name, count, args, out);
    }
    if (stage3d_class(id) && stage3d_arity(id, name, context) != FVM_AVM2_NO_METHOD)
    {
        return call_stage3d(*receiver.object, id, name, count, args, out, frame_.script_.work);
    }
    if (id == NativeStageVideo && stage_video_method(context, name))
    {
        return call_stage_video(*receiver.object, name, count, args, out);
    }
    if (id == NativeShaderFilter)
    {
        return call_shader_filter(*receiver.object, name, count, out);
    }
    if (id == NativeShaderJob)
    {
        return call_shader_job(*receiver.object, name, count, args, out);
    }
    if (klass == NativeTextJustifier && core_name(name, "getJustifierForLocale"))
    {
        return fte_justifier_for_locale(count, args, out);
    }
    if (id == NativeTextBlock && fte_config_arity(id, name) != FVM_AVM2_NO_METHOD)
    {
        return fte_block_method(*receiver.object, name, count, args, out);
    }
    if (fte_justifier_class(id) && core_name(name, "clone"))
    {
        if (count)
        {
            return raise_error(context, NativeArgumentError, "clone expects no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        return clone_fte_config(*receiver.object, out);
    }
    if (klass == NativeFontDescription && core_name(name, "isFontCompatible"))
    {
        return compatible_description(count, args, out);
    }
    if (id == NativeFontDescription && core_name(name, "clone"))
    {
        return clone_description(*receiver.object, count, out);
    }
    if (id == NativeElementFormat && core_name(name, "getFontMetrics"))
    {
        return get_font_metrics(*receiver.object, count, out);
    }
    if (id == NativeElementFormat && core_name(name, "clone"))
    {
        return clone_element_format(*receiver.object, count, out);
    }
    if (id == NativeGroupElement)
    {
        return content_group_method(*receiver.object, name, count, args, out);
    }
    if (id == NativeTextElement && core_name(name, "replaceText"))
    {
        return replace_content_text(*receiver.object, count, args, out);
    }
    if (id == NativeGraphicsPath)
    {
        return graphics_path_method(*receiver.object, name, count, args, out);
    }
    if (klass == NativeXml)
    {
        return xml_settings(name, count, args, out);
    }
    if (player9_class(id) || player9_class(klass))
    {
        return Player9Operation(frame_).call(receiver, id == NoNative ? klass : id, id != NoNative, name, count, args, out);
    }
    if (service_class(id) || service_class(klass))
    {
        return ServiceOperation(frame_).call(receiver, id, klass, name, count, args, out);
    }
    if (id == NativeApplicationDomain)
    {
        if (count != 1)
        {
            return raise_error(context, NativeArgumentError, "Domain lookup expects a name", FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        return lookup(receiver.object, args[0], core_name(name, "hasDefinition"), out);
    }
    if (id == NoNative)
    {
        return host(builtin_class_id(context, receiver), name, count, args, out);
    }
    if (count)
    {
        return raise_error(context, NativeArgumentError, "Library method accepts no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeNamespace || id == NativeQName)
    {
        if (id == NativeQName && core_name(name, "valueOf"))
        {
            out = receiver;
            return FVM_OK;
        }
        return format_name(context, *receiver.object, id, out);
    }
    if (id == NativeStackFrame)
    {
        return stack_string(*receiver.object, out);
    }
    if (core_name(name, "clone"))
    {
        return copy_menu(*receiver.object, out);
    }
    FVM_Object *items = load_object(receiver.object, LibraryFirst);
    FVM_Value hidden;
    fvm_value_boolean(&hidden, 0);
    FVM_Result result = FVM_OK;
    for (size_t i = 0; items && result == FVM_OK && i < sizeof(MenuFlags) / sizeof(*MenuFlags); ++i)
    {
        FVM_Value property;
        fvm_value_string(&property, MenuFlags[i]);
        result = write_record(context, object(items), property, hidden);
    }
    fvm_value_undefined(&out);
    return result;
}
}
