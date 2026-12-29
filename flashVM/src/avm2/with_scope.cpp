/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the dynamic-scope flag when a closure outlives its local stack.
 * RU: Сохранять признак динамической области после выхода из локального кадра.
 */
#include "proxy.hpp"
#include "array_instance.hpp"
#include "core_members.hpp"
#include "builtin_version.hpp"
#include "event_members.hpp"
#include "with_scope.hpp"
#include "activation.hpp"
#include "activation_slots.hpp"
#include "graphics.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "xml_value.hpp"
#include "../standard/movieclip_storage.hpp"
#include <algorithm>

namespace fvm_avm2
{

/* EN/RU: See with_scope.hpp. / См. with_scope.hpp. */
bool with_scope_value(const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_WITH_SCOPE;
}


/* EN/RU: See with_scope.hpp. / См. with_scope.hpp. */
const FVM_Value &scope_receiver_value(const FVM_Value &value)
{
    return with_scope_value(value) ? value.object->resource_result : value;
}


/* [GC:] EN/RU: See with_scope.hpp. / См. with_scope.hpp. */
FVM_Result retain_with_scope(FVM_Context *context, const FVM_Value &receiver, FVM_Value &out)
{
    if (receiver.type == FVM_VALUE_UNDEFINED || receiver.type == FVM_VALUE_NULL ||
        (receiver.type == FVM_VALUE_OBJECT && (!receiver.object || receiver.object->owner != context)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *scope = 0;
    const FVM_Result result = fvm_object_create(context, &scope);
    if (result == FVM_OK)
    {
        scope->resource_kind = FVM_RESOURCE_AVM2_WITH_SCOPE;
        scope->resource_result = receiver;
        scope->resource_result_valid = true;
        out = fvm_movieclip_storage::object(scope);
    }
    return result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
bool Activation::with_scope_at(size_t index) const
{
    return index < outer_count_ ? with_scope_value(outer_[index]) :
        !with_scopes_.empty() && std::binary_search(with_scopes_.begin(), with_scopes_.end(), index - outer_count_ + 1);
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::capture_scope(size_t index, FVM_Value &out)
{
    if (index < outer_count_)
    {
        out = outer_[index];
        return FVM_OK;
    }
    const FVM_Value &value = scopes_[index - outer_count_];
    if (with_scope_at(index))
    {
        return retain_with_scope(script_.context, value, out);
    }
    out = value;
    return FVM_OK;
}

/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::lexical_receiver(const Property &binding, const Instruction &ins, FVM_Value &out)
{
    const Opcode opcode = ins.opcode;
    const FVM_Value *xml_attribute_scope = 0;
    if (opcode != FindDefinition && (method_.lexical_class != FVM_AVM2_NO_CLASS ||
        method_.enclosing != FVM_AVM2_NO_METHOD || method_.activation_count || method_.handler_count || !with_scopes_.empty()))
    {
        const size_t local = scopes_.size() - std::min(ins.arguments, scopes_.size());
        for (size_t depth = outer_count_ + local; depth > 0; --depth)
        {
            const size_t index = depth - 1;
            const FVM_Value &scope = scope_at(index);
            if (with_scope_at(index))
            {
                int present = 0;
                const bool xml = xml_value(script_.context, scope);
                if (xml && binding.xml_attribute && !xml_attribute_scope)
                {
                    xml_attribute_scope = &scope;
                }
                const FVM_Result result = xml && binding.xml_name.local.type == FVM_VALUE_STRING ?
                    XmlOperation(*this).linked_has(*scope.object, binding, present) :
                    binding.xml_only || binding.member.type != FVM_VALUE_STRING ? FVM_OK :
                    has_public_member(scope, binding.member, present);
                if (result != FVM_OK || present)
                {
                    out = scope;
                    return result;
                }
                if (binding.xml_only)
                {
                    continue;
                }
            }
            if (activation_scope(script_.movie, scope))
            {
                size_t slot;
                const FVM_Result result = activation_slot(script_, scope.object, 0, &binding, slot);
                if (result != FVM_NOT_FOUND)
                {
                    out = scope;
                    return result;
                }
                continue;
            }
            const size_t klass = class_index(script_.movie, scope);
            const Instance target = klass == FVM_AVM2_NO_CLASS ? instance(script_.movie, scope) : Instance();
            const bool display = klass == FVM_AVM2_NO_CLASS && display_node(script_.movie, scope);
            if (!display && !target.storage && klass == FVM_AVM2_NO_CLASS)
            {
                continue;
            }
            const ClassMember *member;
            const FVM_Result result = lookup_member(klass, target, scope, binding, AnyMember, false, member);
            if (result != FVM_OK)
            {
                return result;
            }
            FVM_Value dynamic;
            const bool array = target.storage && array_instance_fields(scope.object);
            const FVM_Result own = target.storage && binding.member.type == FVM_VALUE_STRING ?
                read_dynamic(array ? scope.object : target.storage, binding.member, dynamic) : FVM_NOT_FOUND;
            if (own != FVM_OK && own != FVM_NOT_FOUND)
            {
                return own;
            }
            if (member || own == FVM_OK || (proxy_receiver(script_.movie, scope) && proxy_trait(script_.movie, binding)) ||
                (array && array_native_member(core_member_key(script_.movie, binding),
                    native_api_level(script_.movie.swf_version, script_.movie.api_profile))) ||
                (target.storage && event_native_member(event_native_receiver(script_.context, scope), binding.member)) ||
                (display && (has_display_property(scope.object, binding.member,
                display_matches(scope.object, MovieClipType), script_.movie.swf_version) ||
                has_display_method(scope.object, binding.member, script_.movie.swf_version))))
            {
                out = scope;
                return FVM_OK;
            }
        }
        if (xml_attribute_scope)
        {
            out = *xml_attribute_scope;
            return FVM_OK;
        }
        if (opcode != FindProperty && binding.binding == NoBinding && binding.native == NoNative &&
            !application_import(binding))
        {
            return raise_error(script_.context, NativeReferenceError, "Definition is not in scope",
                FVM_AVM2_DEFINITION_MISSING_ERROR);
        }
    }
    if (application_import(binding))
    {
        const FVM_Result result = resolve_package_global(script_, binding, available_, depth_ + 1, out);
        if (result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (opcode != FindProperty)
        {
            return raise_error(script_.context, NativeReferenceError, "Definition is not in this ApplicationDomain",
                FVM_AVM2_DEFINITION_MISSING_ERROR);
        }
    }
    if (opcode == FindProperty && binding.entry >= script_.movie.visible)
    {
        out = script_.global();
        return FVM_OK;
    }
    return script_.resolve(binding.entry, available_, depth_ + 1, out);
}
}
