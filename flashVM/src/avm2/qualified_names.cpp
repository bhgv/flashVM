/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute verified runtime QName operands and default XML namespace instructions.
 * RU: Выполнять проверенные динамические операнды QName и команды пространства XML.
 */
#include "activation.hpp"
#include "class_layout.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "library_values.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "proxy.hpp"
#include "xml_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/native_call_guard.hpp"

namespace fvm_avm2
{
namespace
{
const unsigned int DescendantsError = 1016; /* Descendants requires XML, XMLList or a Proxy override. */


/* EN: Match an exact counted URI without comparing Namespace object identity.
 * RU: Сопоставить точный URI известной длины без сравнения идентичности Namespace. */
bool equal_uri(const FVM_Value &left, const FVM_Value &right)
{
    const size_t size = fvm_value_string_size(&left);
    return right.type == FVM_VALUE_STRING && size == fvm_value_string_size(&right) &&
        (!size || !std::memcmp(left.string, right.string, size));
}


/* EN: Read one candidate from a fixed instance or class layout.
 * RU: Получить один кандидат из таблицы экземпляра или класса. */
const ClassMember *lookup(const FVM_AVM2Movie &movie, size_t klass, size_t lexical, bool statics,
                          size_t space, const FVM_Value &name, MemberAccess access)
{
    const TraitKey key = {space, name.string, fvm_value_string_size(&name)};
    return statics ? static_member(movie, klass, lexical, key, access) :
        named_member(movie, klass, lexical, key, access);
}


/* EN: Find a visible trait for a fixed namespace or the namespaces with a matching URI.
 * RU: Найти доступный трейт для фиксированного пространства или пространств с нужным URI. */
FVM_Result resolve_trait(Script &script, size_t klass, size_t lexical, bool statics,
                         size_t space, const XmlName &name, MemberAccess access, const ClassMember *&out)
{
    out = 0;
    if (klass == FVM_AVM2_NO_CLASS)
    {
        return FVM_OK;
    }
    if (space || (name.uri.type == FVM_VALUE_STRING && !fvm_value_string_size(&name.uri)))
    {
        out = lookup(script.movie, klass, lexical, statics, space ? space : script.movie.public_namespace,
                     name.local, access);
        return FVM_OK;
    }
    if (name.uri.type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    const fvm_detail::map<size_t, FVM_Value> &uris = script.movie.proxy_uris;
    for (fvm_detail::map<size_t, FVM_Value>::const_iterator i = uris.begin(); i != uris.end(); ++i)
    {
        const FVM_Result budget = script.work.step();
        if (budget != FVM_OK)
        {
            return budget;
        }
        if (equal_uri(name.uri, i->second))
        {
            const ClassMember *member = lookup(script.movie, klass, lexical, statics, i->first, name.local, access);
            if (member && out && out != member)
            {
                return raise_error(script.context, NativeReferenceError, "Ambiguous runtime QName", FVM_AVM2_SEALED_READ_ERROR);
            }
            if (member)
            {
                out = member;
            }
        }
    }
    return FVM_OK;
}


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


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::find_qualified_scope(const XmlName &selector, size_t space, bool strict, FVM_Value &out)
{
    FVM_Context *context = script_.context;
    const XmlName fixed = resolve_xml_name(selector, empty_xml_uri());
    const bool public_name = !selector.attribute && (space == script_.movie.public_namespace ||
        (!space && fixed.uri.type == FVM_VALUE_STRING && !fvm_value_string_size(&fixed.uri)));
    const FVM_Value *fallback = 0;
    for (size_t depth = outer_count_ + scopes_.size(); depth > 0; --depth)
    {
        FVM_Result result = script_.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t index = depth - 1;
        const FVM_Value &scope = scope_at(index);
        const bool dynamic_scope = with_scope_at(index);
        if (dynamic_scope && xml_value(context, scope))
        {
            XmlName xml = resolve_xml_name(selector, default_xml_uri());
            if (selector.uri.type == FVM_VALUE_UNDEFINED && fvm_value_string_size(&selector.local) &&
                selector.local.string[0] == '@')
            {
                result = XmlOperation(*this).selection_name(selector.local, selector.attribute, xml);
            }
            int present = 0;
            if (result == FVM_OK)
            {
                result = xml_has_name(*scope.object, xml, script_.work, present);
            }
            if (result != FVM_OK || present)
            {
                out = scope;
                return result;
            }
            if (!fallback && xml.attribute)
            {
                fallback = &scope;
            }
            continue;
        }
        if (selector.attribute)
        {
            continue;
        }
        const size_t klass = class_index(script_.movie, scope);
        const bool statics = klass != FVM_AVM2_NO_CLASS;
        const Instance target = statics ? Instance() : instance(script_.movie, scope);
        const ClassMember *member = 0;
        result = resolve_trait(script_, statics ? klass : target.index, method_.lexical_class,
                               statics, space, fixed, AnyMember, member);
        if (result != FVM_OK || member)
        {
            out = scope;
            return result;
        }
        if (public_name && (dynamic_scope || target.storage || script_.owns(scope)))
        {
            int present = 0;
            result = has_public_member(scope, selector.local, present);
            if (result != FVM_OK || present)
            {
                out = scope;
                return result;
            }
        }
    }
    if (fallback || !strict)
    {
        out = fallback ? *fallback : script_.global();
        return FVM_OK;
    }
    return raise_error(context, NativeReferenceError, "Qualified name is not in scope",
                       FVM_AVM2_DEFINITION_MISSING_ERROR);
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
    XmlName selector = binding.xml_name;
    size_t space = binding.runtime_space;
    if (binding.runtime_name)
    {
        const FVM_Value &key = operands[binding.runtime_namespace];
        if (xml_qname(context, key, selector))
        {
            selector.attribute = selector.attribute || binding.xml_attribute;
            space = 0;
        }
        else if (xml_receiver && !binding.runtime_namespace && binding.xml_name.uri.type == FVM_VALUE_UNDEFINED)
        {
            const FVM_Result result = XmlOperation(*this).selection_name(key, binding.xml_attribute, selector, !deep);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else
        {
            selector.local = key;
            const FVM_Result converted = coerce_operand(selector.local, StringType, FVM_AVM2_NO_CLASS, true);
            if (converted != FVM_OK)
            {
                return converted;
            }
        }
    }
    if (binding.runtime_namespace)
    {
        const FVM_Value &ns = operands[0];
        if (library_value_id(context, ns) != NativeNamespace)
        {
            return raise_error(context, NativeTypeError, "Expected Namespace for a runtime QName", FVM_AVM2_COERCION_ERROR);
        }
        selector.uri = load_slot(ns.object, LibraryFirst);
    }
    if (lexical)
    {
        return find_qualified_scope(selector, space, opcode == FindQualifiedStrictLate, out);
    }
    if (xml_receiver && !call && !build)
    {
        const XmlName xml = resolve_xml_name(selector, default_xml_uri());
        if (write || remove)
        {
            return XmlOperation(*this).update_selection(*receiver.object, xml, write ? args : 0, out);
        }
        return xml_select(*receiver.object, xml, deep, script_.work, out);
    }

    const bool proxy = !super && proxy_receiver(script_.movie, receiver);
    const bool public_name = selector.uri.type == FVM_VALUE_UNDEFINED ||
        (selector.uri.type == FVM_VALUE_STRING && !fvm_value_string_size(&selector.uri));
    if (!super && !proxy && !deep && !selector.attribute && public_name && !space)
    {
        if (call)
        {
            return call_late_property(receiver, selector.local, ins.arguments, args, out);
        }
        if (build)
        {
            FVM_Value klass;
            const FVM_Result result = access_late(receiver, selector.local, 0, klass);
            if (result != FVM_OK)
            {
                return result;
            }
            FVM_ObjectRootScope root(context, klass.type == FVM_VALUE_OBJECT ? klass.object : 0);
            return construct(klass, ins.arguments, args, out);
        }
        if (!remove)
        {
            return access_late(receiver, selector.local, write ? args : 0, out);
        }
    }
    const size_t klass = class_index(script_.movie, receiver);
    const bool statics = !super && klass != FVM_AVM2_NO_CLASS;
    const Instance target = statics ? Instance() : instance(script_.movie, receiver);
    size_t first = statics ? klass : target.index;
    if (super)
    {
        const FVM_Result result = super_base(first, first);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const MemberAccess access = remove ? AnyMember : write ? WriteMember : ReadMember;
    const ClassMember *member = 0;
    if (!selector.attribute && !deep)
    {
        const FVM_Result result = resolve_trait(script_, first, method_.lexical_class,
            statics, space, resolve_xml_name(selector, empty_xml_uri()), access, member);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!member && write)
        {
            const FVM_Result fixed = resolve_trait(script_, first, method_.lexical_class,
                statics, space, resolve_xml_name(selector, empty_xml_uri()), AnyMember, member);
            if (fixed != FVM_OK || member)
            {
                return fixed != FVM_OK ? fixed :
                    raise_error(context, NativeReferenceError, "Cannot write read-only property", FVM_AVM2_READ_ONLY_ERROR);
            }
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
            return call_script(member->target, receiver, ins.arguments, args, out);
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
    if (deep)
    {
        return raise_error(context, NativeTypeError, "Descendants requires XML", DescendantsError);
    }
    if (remove)
    {
        if (public_name && !selector.attribute)
        {
            return remove_property(receiver, selector.local, 0, out);
        }
        fvm_value_boolean(&out, true);
        return FVM_OK;
    }
    if (receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeTypeError, "Invalid property receiver",
            receiver.type == FVM_VALUE_NULL ? FVM_AVM2_NULL_PROPERTY_ERROR : FVM_AVM2_UNDEFINED_PROPERTY_ERROR);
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
