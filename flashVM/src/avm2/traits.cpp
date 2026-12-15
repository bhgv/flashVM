/* Copyright (c) 2026 bhgv
 * EN: Bind fixed script members to namespace-aware static lookups.
 * RU: Связать фиксированные члены скрипта со статическими именами пространств.
 */
#include "core_members.hpp"
#include "amf_contracts.hpp"
#include "prepare.hpp"
#include "abc_ids.h"
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
bool TraitKey::operator==(const TraitKey &other) const
{
    return space == other.space && length == other.length && (!length || std::memcmp(text, other.text, length) == 0);
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
unsigned long hash_key(const TraitKey &key)
{
    unsigned long hash = fvm_detail::hash_key((unsigned long)key.space);
    for (size_t i = 0; i < key.length; ++i)
    {
        hash = (hash ^ (unsigned char)key.text[i]) * 16777619UL;
    }
    return hash;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result read_slot(const Constants &constants, const FVM_ABCTrait &trait, Slot &out)
{
    FVM_Result result = type_at(constants.names, trait.target, out.type);
    out.value_class = FVM_AVM2_NO_CLASS;
    if (result == FVM_UNSUPPORTED && trait.target < constants.names.values.size() &&
        constants.names.values[trait.target].qualified)
    {
        out.type = ClassInstanceType;
        out.value_class = trait.target;
        result = FVM_OK;
    }
    if (result != FVM_OK || out.type == VoidType)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    out.klass = FVM_AVM2_NO_CLASS;
    out.constant = (trait.flags & FVM_ABC_TRAIT_KIND_MASK) == FVM_ABC_TRAIT_CONST;
    out.initialized = trait.value != 0;
    out.namespace_initial = false;
    if (trait.value)
    {
        result = constant_value(constants, trait.value_kind, trait.value, out.initial, out.namespace_initial);
    }
    else
    {
        default_value(out.type, out.initial);
    }
    return result;
}

namespace
{


/* EN: Install one QName, refusing duplicates even if encoded with different pool entries.
 * RU: Зарегистрировать QName, отклоняя дубли из разных записей пула. */
FVM_Result install(Linker &linker, Block &block, const FVM_ABCTrait &trait, const Property &binding)
{
    const Names &names = block.constants.names;
    if (!trait.name || trait.name >= names.values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Name &name = names.values[trait.name];
    if (!name.qualified || !name.text)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value &text = block.constants.strings[name.text];
    const TraitKey key = {name.space, text.string, fvm_value_string_size(&text)};
    if (key.length >= linker.lookup_budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.lookup_budget -= key.length + 1;
    if (!key.length || block.traits.find(key) != block.traits.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    block.traits[key] = binding;
    const size_t package = names.spaces[name.space].package;
    if (package)
    {
        const TraitKey exported = {package, key.text, key.length};
        if (linker.exports.find(exported) != linker.exports.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!linker.charge(sizeof(fvm_detail::map<TraitKey, Property>::entry)))
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.exports[exported] = binding;
    }
    return FVM_OK;
}


/* EN: Match an authored class trait with the already validated instance QName.
 * RU: Сопоставить член класса с проверенным QName записи экземпляра. */
bool declares_class(const Block &block, const FVM_ABCTrait &trait)
{
    const Names &names = block.constants.names;
    if (trait.target >= block.class_names.size() || !trait.name || trait.name >= names.values.size())
    {
        return false;
    }
    const Name &actual = names.values[trait.name];
    const Name &expected = names.values[block.class_names[trait.target]];
    if (!actual.qualified || !actual.text || actual.space != expected.space)
    {
        return false;
    }
    const FVM_Value &name = block.constants.strings[actual.text];
    const FVM_Value &wanted = block.constants.strings[expected.text];
    const size_t length = fvm_value_string_size(&name);
    return length == fvm_value_string_size(&wanted) && std::memcmp(name.string, wanted.string, length) == 0;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result read_script_traits(Linker &linker, Block &block, ScriptLink &script, size_t at, unsigned long count)
{
    FVM_AVM2Movie &movie = linker.movie;
    const size_t width = sizeof(FVM_ABCTrait) +
        sizeof(fvm_detail::map<TraitKey, Property>::entry) + sizeof(fvm_detail::map<unsigned long, size_t>::entry);
    if (count > linker.limit / width || !linker.charge((size_t)count * width))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<FVM_ABCTrait> records(count);
    size_t slots = 0;
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_ABCTrait &record = records[i];
        const FVM_Result result = fvm_abc_read_trait(block.source.data, block.source.size, at, record);
        if (result != FVM_OK)
        {
            return result;
        }
        if (record.flags & ~(FVM_ABC_TRAIT_KIND_MASK | FVM_ABC_TRAIT_METADATA))
        {
            return FVM_UNSUPPORTED;
        }
        const unsigned int kind = record.flags & FVM_ABC_TRAIT_KIND_MASK;
        if (kind == FVM_ABC_TRAIT_SLOT || kind == FVM_ABC_TRAIT_CONST || kind == FVM_ABC_TRAIT_CLASS)
        {
            if (kind == FVM_ABC_TRAIT_CLASS && !declares_class(block, record))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (record.id && script.slot_ids.find(record.id) != script.slot_ids.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (record.id)
            {
                script.slot_ids[record.id] = slots;
            }
            ++slots;
        }
        else if (kind != FVM_ABC_TRAIT_METHOD)
        {
            return FVM_UNSUPPORTED;
        }
    }
    const size_t retained = plan_size(movie);
    if (retained > linker.limit || slots > (linker.limit - retained) / sizeof(Slot))
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t ordinal = 0;
    unsigned long automatic_id = 1;
    for (size_t i = 0; i < records.size(); ++i)
    {
        const FVM_ABCTrait &record = records[i];
        Property binding = Property();
        binding.entry = script.entry;
        binding.exported = false;
        binding.as3_member = binding.byte_array_member = binding.dispatcher_member = false;
        binding.native = NoNative;
        binding.names = binding.name_count = 0;
        fvm_value_undefined(&binding.member);
        if ((record.flags & FVM_ABC_TRAIT_KIND_MASK) == FVM_ABC_TRAIT_METHOD)
        {
            if (record.target >= block.signatures.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            binding.binding = MethodBinding;
            binding.target = block.base + record.target;
            Method &method = movie.methods[binding.target];
            if (method.klass != FVM_AVM2_NO_CLASS ||
                (method.entry != FVM_AVM2_NO_ENTRY && method.entry != script.entry))
            {
                return FVM_INVALID_ARGUMENT;
            }
            method.entry = script.entry;
        }
        else
        {
            if (!record.id)
            {
                while (script.slot_ids.find(automatic_id) != script.slot_ids.end())
                {
                    ++automatic_id;
                }
                script.slot_ids[automatic_id++] = ordinal;
            }
            Slot slot;
            if ((record.flags & FVM_ABC_TRAIT_KIND_MASK) == FVM_ABC_TRAIT_CLASS)
            {
                const size_t index = block.first_class + record.target;
                Class &klass = movie.classes[index];
                if (klass.entry != FVM_AVM2_NO_ENTRY)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                klass.slot = ordinal;
                klass.entry = script.entry;
                slot.type = ObjectType;
                slot.klass = index;
                slot.value_class = FVM_AVM2_NO_CLASS;
                slot.constant = true;
                slot.initialized = false;
                slot.namespace_initial = false;
                default_value(slot.type, slot.initial);
                binding.binding = ClassBinding;
            }
            else
            {
                const FVM_Result result = read_slot(block.constants, record, slot);
                if (result != FVM_OK)
                {
                    return result;
                }
                binding.binding = SlotBinding;
            }
            movie.slots.push_back(slot);
            binding.target = ordinal++;
        }
        if (plan_size(movie) > linker.limit)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const FVM_Result result = install(linker, block, record, binding);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    linker.limit += (size_t)count * sizeof(FVM_ABCTrait);
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_property(Linker &linker, const Block &block, ScriptLink &script,
                         unsigned long name_id, size_t &index, size_t temporary)
{
    FVM_AVM2Movie &movie = linker.movie;
    const Names &names = block.constants.names;
    if (!name_id || name_id >= names.values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::map<unsigned long, size_t>::const_iterator cached = script.names.find(name_id);
    if (cached != script.names.end())
    {
        index = cached->second;
        return FVM_OK;
    }
    const Name &name = names.values[name_id];
    const bool xml_only = name.xml_wildcard || name.xml_attribute || name.xml_any_namespace;
    if (!name.text && !xml_only)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value text = block.constants.strings[name.xml_attribute ? name.attribute_text : name.text];
    if (name.xml_wildcard)
    {
        fvm_value_string(&text, "*");
    }
    const size_t length = fvm_value_string_size(&text);
    if (!length)
    {
        return FVM_UNSUPPORTED;
    }
    Property link = Property();
    link.entry = FVM_AVM2_NO_ENTRY;
    link.exported = false;
    link.as3_member = name.as3_member;
    link.byte_array_member = name.byte_array_member;
    link.dispatcher_member = name.dispatcher_member;
    link.xml_only = xml_only;
    link.xml_attribute = name.xml_attribute;
    link.binding = NoBinding;
    link.target = 0;
    link.native = name.native;
    link.names = movie.member_names.size();
    const NamespaceSet qname = {0, 1, false};
    const NamespaceSet &set = name.qualified || name.xml_any_namespace ? qname : names.sets[name.space];
    const size_t count = xml_only ? 0 : set.count;
    link.name_count = count;
    link.xml_count = name.qualified || name.xml_any_namespace ? 0 : set.count;
    fvm_value_undefined(&link.member);
    if (name.public_member)
    {
        link.member = text;
        link.xml_name.local = text;
    }
    if (link.xml_count)
    {
        link.xml_name.local = text;
    }
    link.xml_name.attribute = name.xml_attribute;
    if (name.xml_any_namespace)
    {
        link.xml_name.local = text;
        link.xml_name.uri.type = FVM_VALUE_NULL;
    }
    else if (!name.public_member && (name.qualified || set.count == 1))
    {
        const size_t space = name.qualified ? name.space : names.namespace_members[set.first];
        const Namespace &selected = names.spaces[space];
        link.public_package = !xml_only && name.qualified && selected.kind == FVM_ABC_PACKAGE_NS &&
            selected.uri && fvm_value_string_size(&block.constants.strings[selected.uri]);
        if (selected.kind == FVM_ABC_NAMESPACE || selected.kind == FVM_ABC_EXPLICIT_NS ||
            selected.kind == FVM_ABC_PACKAGE_NS)
        {
            link.xml_name.local = text;
            link.xml_name.uri = selected.uri ? block.constants.strings[selected.uri] : empty_xml_uri();
        }
    }
    if (xml_only && link.xml_name.local.type != FVM_VALUE_STRING)
    {
        return FVM_UNSUPPORTED;
    }
    if (block.traits.size() || linker.exports.size())
    {
        if (length == (size_t)-1 || count > linker.lookup_budget / (length + 1))
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.lookup_budget -= count * (length + 1);
        size_t matching_space = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const size_t space = name.qualified ? name.space : names.namespace_members[set.first + i];
            const TraitKey key = {space, text.string, length};
            const Property *match = 0;
            fvm_detail::map<TraitKey, Property>::const_iterator member = block.traits.find(key);
            if (member != block.traits.end())
            {
                match = &member->second;
            }
            else if (names.spaces[space].package)
            {
                const TraitKey exported = {names.spaces[space].package, text.string, length};
                member = linker.exports.find(exported);
                if (member != linker.exports.end())
                {
                    match = &member->second;
                }
            }
            if (match)
            {
                if (link.binding != NoBinding && matching_space != space)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                matching_space = space;
                link.binding = match->binding;
                link.target = match->target;
                link.entry = match->entry;
                link.exported = names.spaces[space].package != 0;
            }
        }
    }
    const size_t total = link.xml_count ? link.xml_count : link.name_count;
    const size_t retained = plan_size(movie);
    const size_t width = sizeof(Property) + sizeof(fvm_detail::map<unsigned long, size_t>::entry);
    if (retained > linker.limit || temporary > linker.limit - retained ||
        width > linker.limit - retained - temporary ||
        total > (linker.limit - retained - temporary - width) / sizeof(TraitKey))
    {
        return FVM_OUT_OF_MEMORY;
    }
    index = movie.properties.size();
    for (size_t i = 0; i < total; ++i)
    {
        const size_t space = name.qualified ? name.space : names.namespace_members[set.first + i];
        const TraitKey key = {names.spaces[space].id, text.string, length};
        movie.member_names.push_back(key);
    }
    movie.properties.push_back(link);
    script.names[name_id] = index;
    linker.limit -= sizeof(fvm_detail::map<unsigned long, size_t>::entry);
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_packages(Linker &linker, Block &block)
{
    Names &names = block.constants.names;
    for (size_t i = 1; i < names.spaces.size(); ++i)
    {
        Namespace &space = names.spaces[i];
        if (space.identity != i)
        {
            space.package = names.spaces[space.identity].package;
            space.id = names.spaces[space.identity].id;
            continue;
        }
        const FVM_Value *uri = space.uri ? &block.constants.strings[space.uri] : 0;
        const size_t length = uri ? fvm_value_string_size(uri) : 0;
        const bool protected_space = space.kind == FVM_ABC_PROTECTED_NS || space.kind == FVM_ABC_STATIC_PROTECTED_NS;
        if (!protected_space && space.kind != FVM_ABC_PACKAGE_NS &&
            space.kind != FVM_ABC_PACKAGE_INTERNAL && space.kind != FVM_ABC_NAMESPACE &&
            space.kind != FVM_ABC_EXPLICIT_NS)
        {
            space.id = linker.next_namespace++;
            continue;
        }
        if (length >= linker.lookup_budget)
        {
            return FVM_OUT_OF_MEMORY;
        }
        linker.lookup_budget -= length + 1;
        typedef fvm_detail::map<TraitKey, size_t> Packages;
        const bool public_space = !length && (space.kind == FVM_ABC_PACKAGE_NS ||
            space.kind == FVM_ABC_NAMESPACE);
        const unsigned int kind = public_space ? FVM_ABC_PACKAGE_NS : space.kind;
        const TraitKey spelling = {kind, uri ? uri->string : "", length};
        Packages::const_iterator prior = linker.packages.find(spelling);
        if (prior != linker.packages.end())
        {
            space.id = prior->second;
        }
        else
        {
            if (!linker.charge(sizeof(Packages::entry)))
            {
                return FVM_OUT_OF_MEMORY;
            }
            space.id = linker.next_namespace++;
            linker.packages[spelling] = space.id;
        }
        if (uri && space.kind == FVM_ABC_NAMESPACE)
        {
            link_amf_namespace(linker.movie, *uri, space.id);
            if (core_name(*uri, "http://www.adobe.com/2006/actionscript/flash/proxy"))
            {
                linker.movie.proxy_namespace = space.id;
            }
        }
        if (length && uri && (space.kind == FVM_ABC_NAMESPACE || space.kind == FVM_ABC_PACKAGE_NS ||
            space.kind == FVM_ABC_EXPLICIT_NS) &&
            linker.movie.proxy_uris.find(space.id) == linker.movie.proxy_uris.end())
        {
            typedef fvm_detail::map<size_t, FVM_Value> NamespaceUris;
            const size_t retained = plan_size(linker.movie);
            if (retained > linker.limit || sizeof(NamespaceUris::entry) > linker.limit - retained)
            {
                return FVM_OUT_OF_MEMORY;
            }
            linker.movie.class_bytes += sizeof(NamespaceUris::entry);
            linker.movie.proxy_uris[space.id] = *uri;
        }
        if (public_space)
        {
            linker.movie.public_namespace = space.id;
        }
        space.package = public_space || space.kind == FVM_ABC_PACKAGE_NS ||
            space.kind == FVM_ABC_PACKAGE_INTERNAL ? space.id : 0;
    }
    return FVM_OK;
}
}
