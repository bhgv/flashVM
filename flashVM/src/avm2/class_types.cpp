/* Copyright (c) 2026 bhgv
 * EN: Resolve exact authored class names and linked reference types within one movie.
 * RU: Разрешать точные имена авторских классов и ссылочные типы внутри фильма.
 */
#include "prepare.hpp"

namespace fvm_avm2
{


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result class_definition(Linker &linker, const Block &block, unsigned long name_id, size_t &klass)
{
    klass = FVM_AVM2_NO_CLASS;
    const Names &names = block.constants.names;
    if (linker.movie.classes.empty() || !name_id || name_id >= names.values.size())
    {
        return FVM_OK;
    }
    const Name &name = names.values[name_id];
    if (!name.text || name.xml_any_namespace)
    {
        return FVM_OK;
    }
    size_t space = name.space;
    if (!name.qualified)
    {
        const NamespaceSet &set = names.sets[name.space];
        if (set.count != 1)
        {
            return FVM_OK;
        }
        space = names.namespace_members[set.first];
    }
    const FVM_Value &text = block.constants.strings[name.text];
    const TraitKey local = {space, text.string, fvm_value_string_size(&text)};
    const size_t lookups = names.spaces[space].package ? 2 : 1;
    if (local.length >= linker.lookup_budget || lookups > linker.lookup_budget / (local.length + 1))
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.lookup_budget -= lookups * (local.length + 1);
    const fvm_detail::map<TraitKey, Property>::const_iterator match = block.traits.find(local);
    const Property *binding = match == block.traits.end() ? 0 : &match->second;
    if (!binding && names.spaces[space].package)
    {
        const TraitKey exported = {names.spaces[space].package, local.text, local.length};
        const fvm_detail::map<TraitKey, Property>::const_iterator found = linker.exports.find(exported);
        if (found != linker.exports.end())
        {
            binding = &found->second;
        }
    }
    if (!binding || binding->binding != ClassBinding)
    {
        return FVM_OK;
    }
    const FVM_AVM2Movie &movie = linker.movie;
    const Entry &owner = movie.entries[binding->entry];
    klass = movie.slots[owner.slots + binding->target].klass;
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result resolve_type(Linker &linker, const Block &block, unsigned long name, Type &type, size_t &klass)
{
    const FVM_Result result = class_definition(linker, block, name, klass);
    if (result != FVM_OK)
    {
        return result;
    }
    if (klass != FVM_AVM2_NO_CLASS)
    {
        type = ClassInstanceType;
        return FVM_OK;
    }
    return type_at(block.constants.names, name, type);
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result resolve_runtime_type(Linker &linker, const Block &block, ScriptLink &script,
                                unsigned long name, size_t temporary, Type &type, size_t &klass)
{
    const FVM_Result resolved = resolve_type(linker, block, name, type, klass);
    if (resolved != FVM_UNSUPPORTED)
    {
        return resolved;
    }
    const Name &encoded = block.constants.names.values[name];
    if (!encoded.text || encoded.late_member || encoded.late_namespace || encoded.xml_any_namespace)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Result linked = link_property(linker, block, script, name, klass, temporary);
    if (linked != FVM_OK)
    {
        return linked;
    }
    if (!application_import(linker.movie.properties[klass]))
    {
        return FVM_UNSUPPORTED;
    }
    type = ApplicationClassType;
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result resolve_slot_type(Linker &linker, const Block &block, ScriptLink &script, Slot &slot, size_t reserved)
{
    if (slot.type != ClassInstanceType)
    {
        return FVM_OK;
    }
    const FVM_Result result = resolve_runtime_type(linker, block, script, static_cast<unsigned long>(slot.value_class),
                                                  reserved, slot.type, slot.value_class);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool authored = slot.type == ClassInstanceType || slot.type == ApplicationClassType;
    return authored && slot.initial.type != FVM_VALUE_NULL ? FVM_INVALID_ARGUMENT : FVM_OK;
}
}
