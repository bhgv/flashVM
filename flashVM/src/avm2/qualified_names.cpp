/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute verified runtime QName operands and default XML namespace instructions.
 * RU: Выполнять проверенные динамические операнды QName и команды пространства XML.
 */
#include "activation.hpp"
#include "class_layout.hpp"
#include "core_members.hpp"
#include "external_classes.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "library_dictionary.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "proxy.hpp"
#include "runtime_traits.hpp"
#include "runtime_globals.hpp"
#include "xml_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/numeric_constants.h"
#include <cmath>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
const unsigned int DescendantsError = 1016; /* Descendants requires XML, XMLList or a Proxy override. */


/* EN: Select the dynamic Proxy trait for a normalized runtime operation.
 * RU: Выбрать динамический метод Proxy для нормализованной операции. */
ProxyHook proxy_hook(Opcode opcode)
{
    switch (opcode)
    {
    case SetQualifiedLate: return ProxySet;
    case DeleteQualifiedLate: return ProxyDelete;
    case DescendantsLate: return ProxyDescendants;
    case CallQualifiedLate:
    case CallQualifiedLateVoid: return ProxyCall;
    default: return ProxyGet;
    }
}
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Value Activation::default_xml_uri() const
{
    FVM_Value uri;
    fvm_value_string_bytes(&uri, default_xml_uri_.data(), default_xml_uri_.size());
    return uri;
}


/* [GC:] EN/RU: See library_values.hpp. / См. library_values.hpp. */
FVM_Result namespace_constant(FVM_Context *context, FVM_Value &value)
{
    FVM_NativeCallGuard guard(context);
    FVM_Value uri = value;
    FVM_Result result = fvm_native_result(context, FVM_OK, &uri);
    if (result != FVM_OK)
    {
        return result;
    }
    result = new_library_value(context, NativeNamespace, value);
    if (result == FVM_OK)
    {
        value.object->indexed[LibraryFirst] = uri;
        FVM_Value &prefix = value.object->indexed[LibrarySecond];
        if (fvm_value_string_size(&uri))
        {
            fvm_value_undefined(&prefix);
        }
        else
        {
            prefix = uri;
        }
    }
    return result;
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::xml_namespace_instruction(const Instruction &ins)
{
    if (ins.opcode == PushNamespace)
    {
        FVM_Value ns = ins.literal;
        const FVM_Result result = namespace_constant(script_.context, ns);
        if (result == FVM_OK)
        {
            if (ins.index)
            {
                const ClassLocation owner = protected_namespace_owner(script_.movie, method_.lexical_class, ins.index);
                ns.object->indexed[LibraryFourth] = object(owner.movie ? owner.movie->resource : script_.movie.resource);
                if (owner.movie)
                {
                    fvm_value_number(&ns.object->indexed[LibraryFifth], static_cast<double>(owner.index));
                }
            }
            stack_.push_back(ns);
        }
        return result;
    }
    FVM_Value uri = ins.literal;
    if (ins.opcode == DxnsLate)
    {
        uri = stack_.back();
        if (library_value_id(script_.context, uri) == NativeNamespace)
        {
            uri = load_slot(uri.object, LibraryFirst);
        }
        const FVM_Result status = coerce_operand(uri, StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const size_t size = fvm_value_string_size(&uri);
    if (size > available_)
    {
        return FVM_OUT_OF_MEMORY;
    }
    default_xml_uri_ = fvm_detail::string(uri.string, size);
    if (ins.opcode == DxnsLate)
    {
        stack_.pop_back();
    }
    return FVM_OK;
}


/* [GC:] EN: Resolve one runtime name and dispatch it without modifying the operand stack.
 * RU: Разрешить динамическое имя и выполнить операцию без изменения стека операндов. */
FVM_Result Activation::dispatch_qualified(const Instruction &ins, const Property &binding, const FVM_Value &receiver,
                                           const FVM_Value *operands, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script_.context;
    const Opcode opcode = ins.opcode;
    const bool super = opcode >= GetSuperLate && opcode <= CallSuperLateVoid;
    const bool write = opcode == SetQualifiedLate || opcode == SetSuperLate;
    const bool deep = opcode == DescendantsLate;
    const bool remove = opcode == DeleteQualifiedLate;
    const bool build = opcode == ConstructQualifiedLate;
    const bool call = opcode == CallQualifiedLate || opcode == CallQualifiedLateVoid ||
        opcode == CallSuperLate || opcode == CallSuperLateVoid;
    const bool lexical = opcode == FindQualifiedLate || opcode == FindQualifiedStrictLate;
    const bool xml_receiver = !super && xml_value(context, receiver);
    const size_t klass = class_index(script_.movie, receiver);
    const bool statics = !super && klass != FVM_AVM2_NO_CLASS;
    const Instance target = statics ? Instance() : instance(script_.movie, receiver);
    const size_t owner_entry = super || lexical ? FVM_AVM2_NO_ENTRY : global_entry(script_, receiver);
    const FVM_Value *key = binding.runtime_name ? operands + binding.runtime_namespace : 0;
    XmlName selector = binding.xml_name;
    const Property *set = binding.name_count ? &binding : 0;
    ExternalBase start = {0, FVM_AVM2_NO_CLASS};
    if (!statics && !super && !lexical && !script_.movie.protected_uris.empty())
    {
        start = runtime_instance_class(context, receiver);
    }
    const bool qname = key && !dictionary_value(context, receiver) && xml_qname(context, *key, selector);
    if (qname)
    {
        selector.attribute = selector.attribute || binding.xml_attribute;
        set = 0;
    }
    else if (key)
    {
        /* EN: Array integer indexing selects the indexed storage for a static namespace set.
         * RU: Целый индекс Array выбирает индексированное хранилище при статическом наборе пространств. */
        if ((opcode == GetQualifiedLate || (opcode == SetQualifiedLate && !ins.arguments)) &&
            !binding.runtime_namespace && !selector.attribute && key->type == FVM_VALUE_NUMBER &&
            key->number >= 0 && key->number <= FVM_UINT32_MAX_NUMBER && key->number == std::floor(key->number) &&
            array_receiver(context, receiver))
        {
            return access_late(receiver, *key, write ? args : 0, out);
        }
        if (set && set->runtime_public && !super && !lexical && !deep && !build && !selector.attribute &&
            !statics && !target.storage && !start.movie && owner_entry == FVM_AVM2_NO_ENTRY && (!xml_receiver || call))
        {
            if (call)
            {
                return call_late_property(receiver, *key, ins.arguments, args, out);
            }
            return remove ? delete_late_property(receiver, *key, out) :
                access_late(receiver, *key, write ? args : 0, out);
        }
        FVM_Result converted;
        if (xml_receiver && !binding.runtime_namespace && binding.xml_name.uri.type == FVM_VALUE_UNDEFINED)
        {
            converted = XmlOperation(*this).selection_name(*key, binding.xml_attribute, selector, !deep);
        }
        else
        {
            selector.local = *key;
            converted = coerce_operand(selector.local, StringType, FVM_AVM2_NO_CLASS, true);
        }
        if (converted != FVM_OK)
        {
            return converted;
        }
    }
    if (binding.runtime_namespace && !qname)
    {
        const FVM_Value &ns = operands[0];
        if (library_value_id(context, ns) != NativeNamespace)
        {
            return raise_error(context, NativeTypeError, "Expected Namespace for a runtime QName", FVM_AVM2_COERCION_ERROR);
        }
        selector.uri = load_slot(ns.object, LibraryFirst);
        if (load_object(ns.object, LibraryFourth))
        {
            selector.protected_namespace = ns.object;
        }
    }
    if (lexical)
    {
        return find_qualified_scope(selector, set, opcode == FindQualifiedStrictLate, out);
    }
    const FVM_Result checked = check_property_receiver(receiver, 0, super);
    if (checked != FVM_OK)
    {
        return checked;
    }
    if (owner_entry != FVM_AVM2_NO_ENTRY && !deep)
    {
        const Property *global;
        const FVM_Result result = runtime_global_trait(script_, owner_entry, set, selector, global);
        if (result != FVM_OK)
        {
            return result;
        }
        if (global)
        {
            if (remove)
            {
                fvm_value_boolean(&out, false);
                return FVM_OK;
            }
            if (write)
            {
                const Entry &owner = script_.movie.entries[owner_entry];
                if (global->binding != SlotBinding || script_.movie.slots[owner.slots + global->target].constant)
                {
                    return raise_error(context, NativeReferenceError, "Cannot write read-only script property",
                                       FVM_AVM2_READ_ONLY_ERROR);
                }
                Script script(context, script_.movie, owner_entry, script_.root, script_.work);
                return script.set(global->target, *args, false);
            }
            FVM_Value value;
            const FVM_Result read = read_property(receiver, *global, value);
            if (read != FVM_OK)
            {
                return read;
            }
            if (!call && !build)
            {
                out = value;
                return FVM_OK;
            }
            FVM_ObjectRootScope root(context, value.type == FVM_VALUE_OBJECT ? value.object : 0);
            return build ? construct(value, ins.arguments, args, out) :
                call_value(value, receiver, ins.arguments, args, out);
        }
    }
    if (xml_receiver && !call && !build)
    {
        XmlName xml;
        const FVM_Result prepared = xml_resolve_binding(script_, set, selector, default_xml_uri(), xml);
        if (prepared != FVM_OK)
        {
            return prepared;
        }
        FVM_ObjectRootScope root(context, xml.alternates);
        if (write || remove)
        {
            return XmlOperation(*this).update_selection(*receiver.object, xml, write ? args : 0, out);
        }
        return xml_select(*receiver.object, xml, deep, script_.work, out);
    }

    const bool proxy = !super && !selector.protected_namespace && proxy_receiver(script_.movie, receiver);
    const bool public_name = runtime_public_name(selector, set);
    size_t first = statics ? klass : target.index;
    if (super)
    {
        const FVM_Result result = super_base(first, first);
        if (result != FVM_OK)
        {
            return result;
        }
        start = parent_class(script_.movie, method_.klass);
    }
    else if (!statics && selector.protected_namespace && !start.movie)
    {
        start = runtime_instance_class(context, receiver);
    }
    const MemberAccess access = remove ? AnyMember : write ? WriteMember : ReadMember;
    const ClassMember *member = 0;
    if (!selector.attribute && !deep)
    {
        const FVM_Result result = resolve_runtime_trait(script_, first, method_.lexical_class,
            statics, start, set, selector, access, member);
        if (result == FVM_NOT_FOUND)
        {
            if (!super && public_name && !call && !build && !remove &&
                (loader_instance(context, TextFormatType, receiver) || loader_instance(context, URLRequestType, receiver)))
            {
                return access_late(receiver, selector.local, write ? args : 0, out);
            }
            if (!super && public_name && !call && !build && !remove &&
                loader_instance(context, EventType, receiver))
            {
                const FVM_Result intrinsic = write ? write_loader(context, receiver, selector.local, *args) :
                    read_loader(context, receiver, selector.local, out);
                if (intrinsic != FVM_NOT_FOUND)
                {
                    return intrinsic;
                }
            }
            return raise_error(context, NativeReferenceError, "Property access is prohibited",
                               write ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_WRITE_ONLY_ERROR);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (member)
    {
        if (remove)
        {
            fvm_value_boolean(&out, false);
            return FVM_OK;
        }
        FVM_Object *storage = statics ? receiver.object : target.storage;
        if (write)
        {
            return write_member(*member, receiver, storage, *args, false);
        }
        if (!call && !build)
        {
            return read_member(*member, receiver, storage, out);
        }
        if (super && call && member->binding == MethodBinding)
        {
            return call_member(*member, receiver, ins.arguments, args, out);
        }
        FVM_Value callable;
        const FVM_Result result = read_member(*member, receiver, storage, callable);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope root(context, callable.type == FVM_VALUE_OBJECT ? callable.object : 0);
        return build ? construct(callable, ins.arguments, args, out) :
            call_value(callable, receiver, ins.arguments, args, out);
    }
    if (proxy)
    {
        const ProxyHook hook = proxy_hook(opcode);
        const size_t count = call ? ins.arguments : static_cast<size_t>(write);
        const XmlName name = resolve_xml_name(selector, empty_xml_uri());
        if (!build)
        {
            return ProxyOperation(*this).qualified(receiver, hook, name, count, args, out);
        }
        FVM_Value constructor;
        const FVM_Result result = ProxyOperation(*this).qualified(receiver, hook, name, 0, 0, constructor);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope root(context, constructor.type == FVM_VALUE_OBJECT ? constructor.object : 0);
        return construct(constructor, ins.arguments, args, out);
    }
    if (!super && !deep && !selector.attribute && public_name)
    {
        if (call)
        {
            return call_late_property(receiver, selector.local, ins.arguments, args, out);
        }
        if (build)
        {
            FVM_Value value;
            const FVM_Result result = access_late(receiver, selector.local, 0, value);
            if (result != FVM_OK)
            {
                return result;
            }
            FVM_ObjectRootScope root(context, value.type == FVM_VALUE_OBJECT ? value.object : 0);
            return construct(value, ins.arguments, args, out);
        }
        const FVM_Value &name = write && key && key->type == FVM_VALUE_NUMBER &&
            array_receiver(context, receiver) ? *key : selector.local;
        return remove ? delete_late_property(receiver, name, out) :
            access_late(receiver, name, write ? args : 0, out);
    }
    if (deep)
    {
        return raise_error(context, NativeTypeError, "Descendants requires XML", DescendantsError);
    }
    if (remove)
    {
        fvm_value_boolean(&out, true);
        return FVM_OK;
    }
    return raise_error(context, NativeReferenceError, "Qualified property is unavailable",
        write ? FVM_AVM2_SEALED_WRITE_ERROR : FVM_AVM2_SEALED_READ_ERROR);
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::qualified_property(const Instruction &ins)
{
    const Property &binding = script_.movie.properties[ins.index];
    const bool write = ins.opcode == SetQualifiedLate || ins.opcode == SetSuperLate;
    const size_t operands = static_cast<size_t>(binding.runtime_namespace) + static_cast<size_t>(binding.runtime_name);
    const size_t trailing = write ? 1 : ins.arguments;
    const bool lexical = ins.opcode == FindQualifiedLate || ins.opcode == FindQualifiedStrictLate;
    const size_t receivers = lexical ? 0 : 1;
    const size_t first = stack_.size() - receivers - operands - trailing;
    const FVM_Value receiver = lexical ? script_.global() : stack_[first];
    FVM_Value value;
    const FVM_Result result = dispatch_qualified(ins, binding, receiver, stack_.begin() + first + receivers,
        trailing ? stack_.begin() + first + receivers + operands : 0, value);
    if (result == FVM_OK)
    {
        stack_.resize(first);
        if (!write && ins.opcode != CallQualifiedLateVoid && ins.opcode != CallSuperLateVoid)
        {
            stack_.push_back(value);
        }
    }
    return result;
}
}
