/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve fixed traits while forwarding dynamic operations to Proxy hooks.
 * RU: Сохранять обычные трейты и делегировать динамические операции методам Proxy.
 */
#include "proxy.hpp"
#include "events.hpp"
#include "activation.hpp"
#include "class_layout.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "prepare.hpp"
#include "reader.hpp"
#include "abc_ids.h"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
struct Hook
{
    const char *name;  /* Exact flash_proxy trait name. */
    Type result;       /* ABC return type. */
    Type argument;     /* Fixed first parameter. */
    unsigned int arity; /* Number of fixed parameters. */
    unsigned int error; /* Flash Player default error ID, or zero. */
};

const Hook Hooks[] = {
    {"getProperty", AnyType, AnyType, 1, 2088},
    {"setProperty", VoidType, AnyType, 2, 2089},
    {"callProperty", AnyType, AnyType, 1, 2090},
    {"deleteProperty", BooleanType, AnyType, 1, 2091},
    {"hasProperty", BooleanType, AnyType, 1, 2092},
    {"getDescendants", AnyType, AnyType, 1, 2093},
    {"nextNameIndex", IntType, IntType, 1, 2105},
    {"nextName", StringType, IntType, 1, 2106},
    {"nextValue", AnyType, IntType, 1, 2107},
    {"isAttribute", BooleanType, AnyType, 1, 0}
}; /* Player 9 intrinsic traits, indexed by ProxyHook. */


/* EN: Match an exact QName against the intrinsic traits.
 * RU: Сопоставить точный QName со встроенными методами. */
ProxyHook find_hook(const FVM_AVM2Movie &movie, const TraitKey &key)
{
    if (movie.proxy_namespace && key.space == movie.proxy_namespace)
    {
        for (size_t i = 0; i < sizeof(Hooks) / sizeof(*Hooks); ++i)
        {
            const TraitKey expected = {key.space, Hooks[i].name, std::strlen(Hooks[i].name)};
            if (key == expected)
            {
                return static_cast<ProxyHook>(i);
            }
        }
    }
    return ProxyNoHook;
}


/* [GC:] EN: Create the QName carried by the Proxy dispatch, with a counted local name.
 * RU: Создать QName для передачи методу Proxy, сохраняя известную длину имени. */
FVM_Result proxy_name(FVM_Context *context, FVM_Value name, const FVM_Value &uri, bool attribute, FVM_Value &out)
{
    const FVM_Result created = new_library_value(context, NativeQName, out);
    if (created == FVM_OK)
    {
        out.object->indexed[LibraryFirst] = uri;
        out.object->indexed[LibrarySecond] = name;
        fvm_value_boolean(&out.object->indexed[LibraryThird], attribute);
    }
    return created;
}


/* EN: Apply Proxy's default behavior on a rooted argument when a hook has no override.
 * RU: Выполнить стандартное поведение Proxy для удерживаемого аргумента без переопределения. */
FVM_Result default_hook(FVM_Context *context, ProxyHook hook, const FVM_Value &name, FVM_Value &out)
{
    if (hook == ProxyAttribute)
    {
        const FVM_Value flag = library_value_id(context, name) == NativeQName ?
            load_slot(name.object, LibraryThird) : fvm_movieclip_storage::number(0);
        fvm_value_boolean(&out, flag.type == FVM_VALUE_BOOLEAN && flag.boolean);
        return FVM_OK;
    }
    return raise_error(context, NativeIllegalOperationError, Hooks[hook].name, Hooks[hook].error);
}
}


/* EN/RU: See proxy.hpp. / См. proxy.hpp. */
bool ordinary_base(GlobalNative base)
{
    return base == NativeObject || base == NativeProxy || base == NativeArray ||
        (base != NativeGameInputEvent && base != NativeAudioOutputChangeEvent && base != NativePermissionEvent && event_constructor(base));
}


/* EN/RU: See proxy.hpp. / См. proxy.hpp. */
bool proxy_instance(FVM_Context *context, const FVM_Value &value)
{
    if (library_value_id(context, value) == NativeProxy)
    {
        return true;
    }
    const FVM_AVM2Movie *domain = instance_domain(context, value);
    return domain && proxy_receiver(*domain, value);
}


/* EN/RU: See proxy.hpp. / См. proxy.hpp. */
bool proxy_receiver(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != movie.owner)
    {
        return false;
    }
    if (value.object->resource_kind == FVM_RESOURCE_AVM2_LIBRARY_VALUE)
    {
        return library_value_id(movie.owner, value) == NativeProxy;
    }
    if (value.object->resource_kind != FVM_RESOURCE_AVM2_INSTANCE)
    {
        return false;
    }
    const size_t index = instance(movie, value).index;
    return index != FVM_AVM2_NO_CLASS && movie.classes[index].base == NativeProxy;
}


/* EN/RU: See proxy.hpp. / См. proxy.hpp. */
bool proxy_trait(const FVM_AVM2Movie &movie, const Property &binding)
{
    return binding.name_count == 1 && find_hook(movie, movie.member_names[binding.names]) != ProxyNoHook;
}


/* EN/RU: See proxy.hpp. / См. proxy.hpp. */
FVM_Result check_proxy_override(Linker &linker, const TraitKey &key, const ClassMember &member)
{
    const FVM_AVM2Movie &movie = linker.movie;
    const ProxyHook selected = find_hook(movie, key);
    if (selected == ProxyNoHook)
    {
        return FVM_NOT_FOUND;
    }
    if (selected == ProxyAttribute || member.binding != MethodBinding || !(member.flags & FVM_ABC_TRAIT_OVERRIDE))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Hook &hook = Hooks[selected];
    const Method &method = movie.methods[member.target];
    const Block &block = *linker.blocks[movie.entries[method.entry].block];
    const FVM_ABCMethod &signature = block.signatures[member.target - block.base];
    if (signature.parameters != hook.arity || signature.optional ||
        ((signature.flags & FVM_ABC_METHOD_REST) != 0) != (selected == ProxyCall))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ABCReader parameters(block.source.data, block.source.size, signature.parameter_types);
    unsigned long name = signature.return_type;
    for (size_t i = 0; i <= hook.arity; ++i)
    {
        if (i && !parameters.number(name))
        {
            return FVM_INVALID_ARGUMENT;
        }
        Type type;
        size_t klass;
        const FVM_Result result = resolve_type(linker, block, name, type, klass);
        if (result != FVM_OK || type != (i ? hook.argument : hook.result))
        {
            return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See proxy.hpp. / См. proxy.hpp. */
FVM_Result ProxyOperation::property(const FVM_Value &receiver, ProxyHook hook, const Property &binding,
                                    size_t count, const FVM_Value *args, FVM_Value &out)
{
    const FVM_AVM2Movie &movie = frame_.script_.movie;
    if (binding.xml_only)
    {
        return qualified(receiver, hook, resolve_xml_name(binding.xml_name, empty_xml_uri()), count, args, out);
    }
    FVM_Value name = binding.member, uri, key;
    fvm_value_string(&uri, "");
    if (name.type != FVM_VALUE_STRING && binding.name_count == 1)
    {
        const TraitKey &trait = movie.member_names[binding.names];
        const fvm_detail::map<size_t, FVM_Value>::const_iterator known = movie.proxy_uris.find(trait.space);
        if (known == movie.proxy_uris.end())
        {
            return FVM_NOT_FOUND;
        }
        uri = known->second;
        fvm_value_string_bytes(&name, trait.text, trait.length);
    }
    if (name.type != FVM_VALUE_STRING)
    {
        return FVM_NOT_FOUND;
    }
    const FVM_Result status = proxy_name(movie.owner, name, uri, binding.xml_attribute, key);
    return status == FVM_OK ? call(receiver, hook, key, count, args, out) : status;
}


/* [GC:] EN/RU: See proxy.hpp. / См. proxy.hpp. */
FVM_Result ProxyOperation::qualified(const FVM_Value &receiver, ProxyHook hook, const XmlName &name,
                                    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Value key;
    const FVM_Result status = proxy_name(frame_.script_.context, name.local, name.uri, name.attribute, key);
    return status == FVM_OK ? call(receiver, hook, key, count, args, out) : status;
}


/* [GC:] EN/RU: See proxy.hpp. / См. proxy.hpp. */
FVM_Result ProxyOperation::call(const FVM_Value &receiver, ProxyHook hook, const FVM_Value &key,
                                size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    const size_t index = instance(script.movie, receiver).index;
    const Hook &selected = Hooks[hook];
    const TraitKey trait = {script.movie.proxy_namespace, selected.name, std::strlen(selected.name)};
    const ClassMember *member = named_member(script.movie, index, FVM_AVM2_NO_CLASS, trait, ReadMember);
    if (!member || !trait.space)
    {
        return default_hook(script.context, hook, key, out);
    }
    if (count >= frame_.available_ / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<FVM_Value> actual;
    actual.reserve(count + 1);
    actual.push_back(key);
    FVM_ValueVectorRootScope roots(script.context, actual);
    if (hook < ProxyNextIndex && hook != ProxyHas && library_value_id(script.context, actual[0]) != NativeQName)
    {
        FVM_Result status = frame_.coerce_operand(actual[0], StringType, FVM_AVM2_NO_CLASS, true);
        if (status == FVM_OK)
        {
            FVM_Value uri, qualified;
            fvm_value_string(&uri, "");
            status = proxy_name(script.context, actual[0], uri, false, qualified);
            if (status == FVM_OK)
            {
                actual[0] = qualified;
            }
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    for (size_t i = 0; i < count; ++i)
    {
        actual.push_back(args[i]);
    }
    return frame_.call_script(member->target, receiver, actual.size(), actual.begin(), out);
}


/* [GC:] EN/RU: See proxy.hpp. / См. proxy.hpp. */
FVM_Result ProxyOperation::base_call(const FVM_Value &receiver, const Property &binding, size_t count,
                                     const FVM_Value *args, FVM_Value &out)
{
    const FVM_AVM2Movie &movie = frame_.script_.movie;
    if (binding.name_count != 1 || !proxy_receiver(movie, receiver))
    {
        return FVM_NOT_FOUND;
    }
    const ProxyHook hook = find_hook(movie, movie.member_names[binding.names]);
    if (hook == ProxyNoHook)
    {
        return FVM_NOT_FOUND;
    }
    if (count < Hooks[hook].arity || (hook != ProxyCall && count != Hooks[hook].arity))
    {
        return raise_error(movie.owner, NativeArgumentError, "Wrong Proxy hook arity", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    return default_hook(movie.owner, hook, args[0], out);
}
}
