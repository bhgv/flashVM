/* Copyright (c) 2026 bhgv
 * EN: Install fixed instance traits in base order and check overrides before execution.
 * RU: Устанавливать фиксированные члены от базы и проверять переопределения до исполнения.
 */
#include "prepare.hpp"
#include "class_layout.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Classify an ABC trait by the side of the property it defines.
 * RU: Определить сторону свойства, заданную членом ABC. */
BindingKind member_kind(unsigned int trait)
{
    switch (trait)
    {
    case FVM_ABC_TRAIT_SLOT:
    case FVM_ABC_TRAIT_CONST:
        return SlotBinding;
    case FVM_ABC_TRAIT_METHOD:
        return MethodBinding;
    case FVM_ABC_TRAIT_GETTER:
        return GetterBinding;
    case FVM_ABC_TRAIT_SETTER:
        return SetterBinding;
    default:
        return NoBinding;
    }
}


/* EN: Verify that the paired binding (if present) is the complementary accessor.
 * RU: Проверить, что найденный парный член представляет дополнительный аксессор. */
bool compatible_side(BindingKind kind, const InstanceMember *other)
{
    return !other || other->binding == NoBinding ||
        (kind == GetterBinding && other->binding == SetterBinding) ||
        (kind == SetterBinding && other->binding == GetterBinding);
}


/* EN: Check one accessor's parameter count and return shape before publication.
 * RU: Проверить число аргументов аксессора и форму результата до публикации. */
FVM_Result accessor_signature(Linker &linker, const Block &block, unsigned long index, BindingKind kind)
{
    const FVM_ABCMethod &method = block.signatures[index];
    if (kind == MethodBinding)
    {
        return FVM_OK;
    }
    const bool getter = kind == GetterBinding;
    if (method.parameters != (getter ? 0U : 1U) || method.optional)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Type result;
    size_t result_class;
    const FVM_Result status = resolve_type(linker, block, method.return_type, result, result_class);
    if (status != FVM_OK)
    {
        return status;
    }
    return (getter ? result != VoidType : result == VoidType) ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Verify override visibility, kind, finality and signature against the parent.
 * RU: Проверить видимость, вид, запрет и сигнатуру переопределения относительно базы. */
FVM_Result check_override(Linker &linker, size_t owner, const TraitKey &key, const InstanceMember &member)
{
    const bool setter = member.binding == SetterBinding;
    const Class &klass = linker.movie.classes[owner];
    const InstanceMember *previous = named_member(linker.movie, klass.base_class, owner, key,
                                                  setter ? WriteMember : ReadMember);
    const InstanceMember *other = named_member(linker.movie, klass.base_class, owner, key,
                                               setter ? ReadMember : WriteMember);
    if (!compatible_side(member.binding, other) && (!previous || previous != other))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool override_flag = (member.flags & FVM_ABC_TRAIT_OVERRIDE) != 0;
    if (!previous)
    {
        return override_flag ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    if (!override_flag || previous->binding != member.binding || member.binding == SlotBinding ||
        (previous->flags & FVM_ABC_TRAIT_FINAL))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return verify_override(linker, previous->target, member.target);
}


/* EN: Record a typed field and defer its slot number if the compiler requested automatic layout.
 * RU: Записать типизированное поле и отложить его номер при автоматической раскладке. */
FVM_Result add_field(Linker &linker, const Block &block, const FVM_ABCTrait &trait, Class &klass,
                     InstanceMember &member, fvm_detail::vector<size_t> &automatic)
{
    if (trait.id > FVM_AVM2_SLOT_ID_MAX || (trait.id &&
        (klass.slot_ids.find(trait.id) != klass.slot_ids.end() ||
            (klass.base_class != FVM_AVM2_NO_CLASS && trait.id <= linker.movie.classes[klass.base_class].highest_slot))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    InstanceField field;
    field.private_name = member.private_name;
    FVM_Result result = read_slot(block.constants, trait, field.slot);
    if (result == FVM_OK)
    {
        result = resolve_slot_type(linker, block, field.slot);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    member.target = linker.movie.fields.size();
    linker.movie.fields.push_back(field);
    if (trait.id)
    {
        klass.slot_ids[trait.id] = member.target;
        if (trait.id > klass.highest_slot)
        {
            klass.highest_slot = trait.id;
        }
    }
    else
    {
        automatic.push_back(member.target);
    }
    return FVM_OK;
}


/* EN: Install one instance trait with its declaring class, never replacing an own declaration.
 * RU: Установить член экземпляра с его классом, сохраняя уже зарегистрированные объявления. */
FVM_Result add_member(Linker &linker, const Block &block, size_t owner, const FVM_ABCTrait &trait,
                      fvm_detail::vector<size_t> &automatic)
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
    const unsigned int attributes = FVM_ABC_TRAIT_FINAL | FVM_ABC_TRAIT_OVERRIDE;
    const BindingKind kind = member_kind(trait.flags & FVM_ABC_TRAIT_KIND_MASK);
    if (kind == NoBinding ||
        (trait.flags & ~(attributes | FVM_ABC_TRAIT_KIND_MASK | FVM_ABC_TRAIT_METADATA)))
    {
        return FVM_UNSUPPORTED;
    }
    const Class &declaring = linker.movie.classes[owner];
    if ((kind == SlotBinding && (trait.flags & attributes)) ||
        (declaring.interface_type && (kind == SlotBinding || (trait.flags & attributes))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Namespace &space = names.spaces[name.space];
    const FVM_Value &text = block.constants.strings[name.text];
    const TraitKey key = {space.id, text.string, fvm_value_string_size(&text)};
    Class &klass = linker.movie.classes[owner];
    if (!key.length || (space.kind == FVM_ABC_PROTECTED_NS && space.id != klass.protected_namespace) ||
        (klass.interface_type && space.kind != FVM_ABC_NAMESPACE && space.kind != FVM_ABC_PACKAGE_NS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (key.length >= linker.lookup_budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.lookup_budget -= key.length + 1;
    InstanceTraits own = {{NoBinding, 0, 0, false}, {NoBinding, 0, 0, false}};
    const fvm_detail::map<TraitKey, InstanceTraits>::const_iterator old = klass.members.find(key);
    if (old != klass.members.end())
    {
        own = old->second;
    }
    const bool setter = kind == SetterBinding;
    InstanceMember &side = setter ? own.write : own.read;
    if (side.binding != NoBinding || !compatible_side(kind, setter ? &own.read : &own.write))
    {
        return FVM_INVALID_ARGUMENT;
    }

    InstanceMember member = {kind, 0, trait.flags & attributes, space.kind == FVM_ABC_PRIVATE_NS};
    FVM_Result result;
    if (kind == SlotBinding)
    {
        result = check_override(linker, owner, key, member);
        if (result == FVM_OK)
        {
            result = add_field(linker, block, trait, klass, member, automatic);
        }
    }
    else
    {
        if (trait.target >= block.signatures.size() || (klass.interface_type && block.bodies[trait.target].code))
        {
            return FVM_INVALID_ARGUMENT;
        }
        member.target = block.base + trait.target;
        Method &method = linker.movie.methods[member.target];
        if (method.klass != FVM_AVM2_NO_CLASS || method.entry != FVM_AVM2_NO_ENTRY)
        {
            return FVM_INVALID_ARGUMENT;
        }
        method.klass = owner;
        method.entry = klass.entry;
        result = accessor_signature(linker, block, trait.target, kind);
        if (result == FVM_OK)
        {
            result = check_override(linker, owner, key, member);
        }
    }
    if (result == FVM_OK)
    {
        side = member;
        if (kind == SlotBinding)
        {
            own.write = member;
        }
        klass.members[key] = own;
    }
    return result;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_instance_members(Linker &linker, const Block &block, size_t owner, const FVM_ABCInstance &instance)
{
    const size_t width = sizeof(InstanceField) + sizeof(fvm_detail::map<TraitKey, InstanceTraits>::entry) +
        sizeof(fvm_detail::map<unsigned long, size_t>::entry) + sizeof(size_t);
    const size_t retained = plan_size(linker.movie);
    if (retained > linker.limit || instance.trait_count > (linker.limit - retained) / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.movie.class_bytes += instance.trait_count * (width - sizeof(InstanceField));
    Class &klass = linker.movie.classes[owner];
    const unsigned long inherited = klass.base_class == FVM_AVM2_NO_CLASS ?
        0 : linker.movie.classes[klass.base_class].highest_slot;
    klass.first_field = linker.movie.fields.size();
    klass.highest_slot = inherited;
    fvm_detail::vector<size_t> automatic;
    size_t cursor = instance.traits;
    for (unsigned long i = 0; i < instance.trait_count; ++i)
    {
        FVM_ABCTrait trait;
        FVM_Result result = fvm_abc_read_trait(block.source.data, block.source.size, cursor, trait);
        if (result == FVM_OK)
        {
            result = add_member(linker, block, owner, trait, automatic);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    klass.field_count = linker.movie.fields.size() - klass.first_field;
    unsigned long id = inherited;
    for (size_t i = 0; i < automatic.size(); ++i)
    {
        do
        {
            if (id == FVM_AVM2_SLOT_ID_MAX)
            {
                return FVM_INVALID_ARGUMENT;
            }
            ++id;
        } while (klass.slot_ids.find(id) != klass.slot_ids.end());
        klass.slot_ids[id] = automatic[i];
    }
    if (id > klass.highest_slot)
    {
        klass.highest_slot = id;
    }
    return FVM_OK;
}
}
