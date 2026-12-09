/* Copyright (c) 2026 bhgv
 * EN: Bind fixed script members to namespace-aware static lookups.
 * RU: Связать фиксированные члены скрипта со статическими именами пространств.
 */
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


namespace
{


/* EN: Parse a fixed slot, preserving its declared default and mutability.
 * RU: Прочитать фиксированный слот, сохраняя значение по умолчанию и изменяемость. */
FVM_Result make_slot(const Constants &constants, const FVM_ABCTrait &trait, Slot &out)
{
    FVM_Result result = type_at(constants.names, trait.target, out.type);
    if (result != FVM_OK || out.type == VoidType)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    out.constant = (trait.flags & FVM_ABC_TRAIT_KIND_MASK) == FVM_ABC_TRAIT_CONST;
    out.initialized = trait.value != 0;
    if (trait.value)
    {
        result = constant_value(constants, trait.value_kind, trait.value, out.initial);
    }
    else
    {
        default_value(out.type, out.initial);
    }
    return result;
}


/* EN: Install one QName, refusing duplicates even if encoded with different pool entries.
 * RU: Зарегистрировать QName, отклоняя дубли из разных записей пула. */
FVM_Result install(Block &block, const FVM_ABCTrait &trait, const Property &binding)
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
    if (!key.length || block.traits.find(key) != block.traits.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    block.traits[key] = binding;
    return FVM_OK;
}


/* EN: Match an authored class trait with the already validated instance QName.
 * RU: Сопоставить член класса с проверенным QName записи экземпляра. */
bool declares_document(const Block &block, const FVM_ABCTrait &trait)
{
    const Names &names = block.constants.names;
    if (trait.target || !trait.name || trait.name >= names.values.size())
    {
        return false;
    }
    const Name &actual = names.values[trait.name];
    const Name &expected = names.values[block.class_name];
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
FVM_Result read_script_traits(const unsigned char *data, size_t size, size_t at, unsigned long count,
                              FVM_AVM2Movie &movie, Block &block, size_t &limit)
{
    const size_t width = sizeof(FVM_ABCTrait) +
        sizeof(fvm_detail::map<TraitKey, Property>::entry) + sizeof(fvm_detail::map<unsigned long, size_t>::entry);
    if (count > limit / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= (size_t)count * width;
    fvm_detail::vector<FVM_ABCTrait> records(count);
    size_t slots = 0;
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_ABCTrait &record = records[i];
        const FVM_Result result = fvm_abc_read_trait(data, size, at, record);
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
            if (kind == FVM_ABC_TRAIT_CLASS && (!block.document_class || !declares_document(block, record)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (record.id && block.slot_ids.find(record.id) != block.slot_ids.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (record.id)
            {
                block.slot_ids[record.id] = slots;
            }
            ++slots;
        }
        else if (kind != FVM_ABC_TRAIT_METHOD)
        {
            return FVM_UNSUPPORTED;
        }
    }
    const size_t retained = plan_size(movie);
    if (retained > limit || slots > (limit - retained) / sizeof(Slot))
    {
        return FVM_OUT_OF_MEMORY;
    }
    size_t ordinal = 0;
    unsigned long automatic_id = 1;
    for (size_t i = 0; i < records.size(); ++i)
    {
        const FVM_ABCTrait &record = records[i];
        Property binding;
        binding.native = NoNative;
        fvm_value_undefined(&binding.member);
        if ((record.flags & FVM_ABC_TRAIT_KIND_MASK) == FVM_ABC_TRAIT_METHOD)
        {
            if (record.target >= block.signatures.size())
            {
                return FVM_INVALID_ARGUMENT;
            }
            binding.binding = MethodBinding;
            binding.target = block.base + record.target;
        }
        else
        {
            if (!record.id)
            {
                while (block.slot_ids.find(automatic_id) != block.slot_ids.end())
                {
                    ++automatic_id;
                }
                block.slot_ids[automatic_id++] = ordinal;
            }
            Slot slot;
            if ((record.flags & FVM_ABC_TRAIT_KIND_MASK) == FVM_ABC_TRAIT_CLASS)
            {
                if (movie.document_class.slot != (size_t)-1)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                movie.document_class.slot = ordinal;
                slot.type = ObjectType;
                slot.constant = true;
                slot.initialized = false;
                default_value(slot.type, slot.initial);
                binding.binding = ClassBinding;
            }
            else
            {
                const FVM_Result result = make_slot(block.constants, record, slot);
                if (result != FVM_OK)
                {
                    return result;
                }
                binding.binding = SlotBinding;
            }
            movie.slots.push_back(slot);
            binding.target = ordinal++;
        }
        const FVM_Result result = install(block, record, binding);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_property(FVM_AVM2Movie &movie, Block &block, unsigned long name_id, size_t &index, size_t limit)
{
    const Names &names = block.constants.names;
    if (!name_id || name_id >= names.values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (block.linked_names[name_id])
    {
        index = block.linked_names[name_id] - 1;
        return FVM_OK;
    }
    const Name &name = names.values[name_id];
    if (!name.text)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Value &text = block.constants.strings[name.text];
    const size_t length = fvm_value_string_size(&text);
    if (!length)
    {
        return FVM_UNSUPPORTED;
    }
    Property link;
    link.binding = NoBinding;
    link.target = 0;
    link.native = name.native;
    fvm_value_undefined(&link.member);
    if (name.public_member)
    {
        link.member = text;
    }
    if (block.traits.size())
    {
        const NamespaceSet qname = {0, 1};
        const NamespaceSet &set = name.qualified ? qname : names.sets[name.space];
        const size_t count = set.count;
        if (length == (size_t)-1 || count > block.link_budget / (length + 1))
        {
            return FVM_OUT_OF_MEMORY;
        }
        block.link_budget -= count * (length + 1);
        size_t matching_space = 0;
        for (size_t i = 0; i < count; ++i)
        {
            const size_t space = name.qualified ? name.space : names.namespace_members[set.first + i];
            const TraitKey key = {space, text.string, length};
            fvm_detail::map<TraitKey, Property>::const_iterator member = block.traits.find(key);
            if (member != block.traits.end())
            {
                if (link.binding != NoBinding && matching_space != space)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                matching_space = space;
                link.binding = member->second.binding;
                link.target = member->second.target;
            }
        }
    }
    const size_t retained = plan_size(movie);
    if (retained > limit || sizeof(Property) > limit - retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    index = movie.properties.size();
    movie.properties.push_back(link);
    block.linked_names[name_id] = index + 1;
    return FVM_OK;
}
}
