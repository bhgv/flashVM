/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind class aliases, reflection and response-free URL requests in the active owner.
 * RU: Псевдонимы классов, рефлексия и запросы URL без результата в текущем владельце.
 */
#include "movie_security.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/property.h"
#include "flashvm/debug.h"
#include "../core/sampler_state.hpp"
#include "instance.hpp"
#include "library_services.hpp"
#include "loader.hpp"
#include "url_request.hpp"
#include "reflection.hpp"
#include "xml_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/data/data_internal.hpp"
#include "../standard/xml/xml_internal.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char AliasTable[] = "__avm2_class_aliases"; /* Strong owner-local alias registry. */


/* EN: Append a fixed XML spelling. / RU: Добавить фиксированную строку XML. */
void append(fvm_detail::vector<char> &xml, const char *data)
{
    while (*data)
    {
        xml.push_back(*data++);
    }
}


/* EN: Add a counted value to a quoted XML attribute, escaping special bytes.
 * RU: Добавить строку заданной длины в атрибут XML с экранированием. */
void attribute(fvm_detail::vector<char> &xml, const char *name, const char *data, size_t size)
{
    xml.push_back(' ');
    append(xml, name);
    append(xml, "=\"");
    for (size_t i = 0; i < size; ++i)
    {
        switch (data[i])
        {
        case '&':
            append(xml, "&amp;");
            break;
        case '<':
            append(xml, "&lt;");
            break;
        case '"':
            append(xml, "&quot;");
            break;
        default:
            xml.push_back(data[i]);
            break;
        }
    }
    xml.push_back('"');
}


/* EN: Select the XML element that describes one public trait.
 * RU: Выбрать элемент XML для открытого трейта. */
const char *trait_name(const ClassTraits &traits)
{
    if (traits.read.binding == MethodBinding)
    {
        return "method";
    }
    if (traits.read.binding == GetterBinding || traits.write.binding == SetterBinding)
    {
        return "accessor";
    }
    return traits.write.binding == SlotBinding ? "variable" : "constant";
}


/* EN: List the exact public names of an authored class's own traits.
 * RU: Перечислить точные открытые имена собственных трейтов авторского класса. */
FVM_Result describe_members(Script &script, const MemberLayout &layout, fvm_detail::vector<char> &xml)
{
    typedef fvm_detail::map<TraitKey, ClassTraits> TraitTable;
    for (TraitTable::const_iterator it = layout.members.begin(); it != layout.members.end(); ++it)
    {
        const FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (it->first.space == script.movie.public_namespace)
        {
            xml.push_back('<');
            append(xml, trait_name(it->second));
            attribute(xml, "name", it->first.text, it->first.length);
            append(xml, "/>");
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See library_services.hpp. / См. library_services.hpp. */
FVM_Object *class_aliases(FVM_Context *context)
{
    return fvm_xml::edge(context->global, AliasTable);
}


/* [GC:] EN: Run an owner-scoped global service. Arguments are rooted by Activation.
 * RU: Вызвать общую службу владельца. Аргументы удерживаются Activation. */
FVM_Result ServiceOperation::global(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    fvm_value_undefined(&out);
    if (id == NativeShowRedrawRegions)
    {
        if (!count || count > 2)
        {
            return raise_error(context, NativeArgumentError, "Invalid redraw arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        FVM_Value enable = args[0], color = count == 2 ? args[1] : number(0xff0000);
        FVM_Result result = frame_.coerce_operand(enable, BooleanType, FVM_AVM2_NO_CLASS);
        if (result == FVM_OK)
        {
            result = frame_.coerce_operand(color, UIntType, FVM_AVM2_NO_CLASS);
        }
        if (result == FVM_OK)
        {
            context->redraw_outline = enable.boolean != 0;
            context->redraw_outline_rgb = static_cast<unsigned long>(color.number);
            result = fvm_stage_request_update(context);
        }
        return result;
    }
    const size_t arity = id == NativeRegisterClassAlias ? 2 : id == NativeEnterDebugger ? 0 : 1;
    if (count != arity)
    {
        return raise_error(context, NativeArgumentError, "Invalid Player 9 utility arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeEnterDebugger)
    {
        return context->execution_mode.breakpoint_handler ? fvm_debug_step_action(context) : FVM_OK;
    }
    if (id == NativeProfile)
    {
        FVM_Value active = args[0];
        const FVM_Result result = coerce(context, active, BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (active.boolean)
        {
            return fvm_sampler_start(*context);
        }
        fvm_sampler_pause(*context);
        return FVM_OK;
    }
    if (id == NativeSendToURL)
    {
        if (!loader_instance(context, URLRequestType, args[0]))
        {
            return raise_error(context, NativeTypeError, "Expected URLRequest", FVM_AVM2_COERCION_ERROR);
        }
        FVM_Value url, ignored;
        FVM_Result result = url_request_vfs_path(*args[0].object, url);
        if (result == FVM_OK)
        {
            result = check_movie_url(context, url);
        }
        FVM_Object *target = 0;
        if (result == FVM_OK)
        {
            result = fvm_object_create(context, &target);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope root(context, target);
        result = fvm_data::initialize(context, target);
        if (result == FVM_OK)
        {
            result = fvm_data::request(context, target, url, &ignored);
        }
        return result;
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    if (id == NativeDescribeType)
    {
        ReflectionOperation reflection(frame_);
        FVM_Result result = reflection.call(NativeGetQualifiedClassName, 1, args, values[0]);
        if (result == FVM_OK)
        {
            result = reflection.call(NativeGetQualifiedSuperclassName, 1, args, values[1]);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t token = class_index(script.movie, args[0]);
        const Instance instance_value = instance(script.movie, args[0]);
        const bool class_value = token != FVM_AVM2_NO_CLASS || builtin_class_id(context, args[0]) != NoNative;
        const size_t index = class_value ? token : instance_value.index;
        const Class *klass = index < script.movie.classes.size() ? &script.movie.classes[index] : 0;
        fvm_detail::vector<char> xml;
        append(xml, "<type");
        attribute(xml, "name", values[0].string, fvm_value_string_size(&values[0]));
        if (values[1].type == FVM_VALUE_STRING)
        {
            attribute(xml, "base", values[1].string, fvm_value_string_size(&values[1]));
        }
        append(xml, class_value ? " isStatic=\"true\"" : " isStatic=\"false\"");
        append(xml, klass && !klass->sealed ? " isDynamic=\"true\"" : " isDynamic=\"false\"");
        append(xml, klass && !klass->final_class ? " isFinal=\"false\">" : " isFinal=\"true\">");
        if (klass)
        {
            result = describe_members(script, class_value ? klass->statics : klass->instance, xml);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        append(xml, "</type>");
        result = fvm_value_string_bytes(&values[0], xml.begin(), xml.size());
        return result == FVM_OK ? XmlOperation(frame_).construct(NativeXml, 1, &values[0], false, out) : result;
    }

    values[0] = args[0];
    FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
    if (result != FVM_OK)
    {
        return result;
    }
    const fvm_detail::string name(values[0].string, fvm_value_string_size(&values[0]));
    FVM_Object *registry = class_aliases(context);
    if (id == NativeGetClassByAlias)
    {
        if (registry)
        {
            const Properties::const_iterator found = registry->properties.find(name);
            if (found != registry->properties.end())
            {
                out = found->second;
                return FVM_OK;
            }
        }
        return raise_error(context, NativeReferenceError, "Class alias is not registered", 1014);
    }
    values[1] = args[1];
    result = frame_.coerce_operand(values[1], ClassType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK || !values[1].object)
    {
        return result != FVM_OK ? result :
            raise_error(context, NativeTypeError, "Class alias requires a class", 2007);
    }
    if (!registry)
    {
        result = fvm_object_create(context, &registry);
        if (result != FVM_OK)
        {
            return result;
        }
        context->global->properties[AliasTable] = object(registry);
        context->global->attributes[AliasTable] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    registry->properties[name] = values[1];
    return FVM_OK;
}
}
