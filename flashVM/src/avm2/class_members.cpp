/* Copyright (c) 2026 bhgv
 * EN: Link static and instance traits and check instance overrides before execution.
 * RU: Связывать статические члены и члены экземпляров и проверять переопределения.
 */
#include "proxy.hpp"
#include "events.hpp"
#include "event_members.hpp"
#include "prepare.hpp"
#include "external_classes.hpp"
#include "abc_ids.h"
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
bool compatible_side(BindingKind kind, const ClassMember *other)
{
    return !other || other->binding == NoBinding ||
        (kind == GetterBinding && other->binding == SetterBinding) ||
        (kind == SetterBinding && other->binding == GetterBinding);
}


/* EN: Check one accessor's parameter count and return shape before publication.
 * RU: Проверить число аргументов аксессора и форму результата до публикации. */
FVM_Result accessor_signature(Linker &linker, const Block &block, ScriptLink &script, unsigned long index,
                              BindingKind kind, size_t reserved)
{
    const FVM_ABCMethod &method = block.signatures[index];
    if (kind == MethodBinding)
    {
        return FVM_OK;
    }
    const bool getter = kind == GetterBinding;
    if (method.parameters != (getter ? 0U : 1U) || method.optional || (method.flags & FVM_ABC_METHOD_REST))
    {
        return FVM_INVALID_ARGUMENT;
    }
    Type result;
    size_t result_class;
    const FVM_Result status = resolve_runtime_type(linker, block, script, method.return_type, reserved, result, result_class);
    if (status != FVM_OK)
    {
        return status;
    }
    // EN: A setter without an explicit return annotation has the wildcard result type.
    // RU: Сеттер без явной аннотации возврата имеет тип результата «любой».
    return (getter ? result != VoidType : result == VoidType || result == AnyType) ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Verify override visibility, kind, finality and signature against the parent.
 * RU: Проверить видимость, вид, запрет и сигнатуру переопределения относительно базы. */
FVM_Result check_override(Linker &linker, size_t owner, const TraitKey &key, const ClassMember &member)
{
    const bool setter = member.binding == SetterBinding;
    const Class &klass = linker.movie.classes[owner];
    const MemberAccess access = setter ? WriteMember : ReadMember;
    const MemberAccess opposite = setter ? ReadMember : WriteMember;
    const ClassMember *previous = named_member(linker.movie, klass.base_class, owner, key, access);
    const ClassMember *other = named_member(linker.movie, klass.base_class, owner, key, opposite);
    if (klass.protected_namespace && key.space == klass.protected_namespace)
    {
        const ExternalBase base = parent_class(linker.movie, owner);
        if (base.movie)
        {
            previous = inherited_protected_member(*base.movie, base.index, key, access);
            other = inherited_protected_member(*base.movie, base.index, key, opposite);
        }
    }
    else if (key.space == linker.movie.public_namespace)
    {
        const ExternalBase base = foreign_ancestor(linker.movie, owner);
        if (base.movie)
        {
            previous = previous ? previous : inherited_public_member(*base.movie, base.index, key, access);
            other = other ? other : inherited_public_member(*base.movie, base.index, key, opposite);
        }
    }
    const bool override_flag = (member.flags & FVM_ABC_TRAIT_OVERRIDE) != 0;
    if (member.binding == SlotBinding && previous && previous->binding == SlotBinding)
    {
        // EN: Raw ABC can shadow a base field with a distinct slot in the derived layout.
        // RU: ABC может затенить поле базы отдельным слотом производного класса.
        return override_flag ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    if (!compatible_side(member.binding, other) && (!previous || previous != other))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!previous)
    {
        if (event_constructor(klass.base))
        {
            const FVM_Result intrinsic = check_event_override(linker, klass.base, key, member);
            if (intrinsic != FVM_NOT_FOUND)
            {
                return intrinsic;
            }
        }
        if (klass.base == NativeProxy)
        {
            const FVM_Result intrinsic = check_proxy_override(linker, key, member);
            if (intrinsic != FVM_NOT_FOUND)
            {
                return intrinsic;
            }
        }
        return override_flag ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    if (!override_flag || previous->binding != member.binding || member.binding == SlotBinding ||
        (previous->flags & FVM_ABC_TRAIT_FINAL))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return previous->domain ? verify_external_override(linker, *previous, member.target) :
        verify_override(linker, previous->target, member.target);
}


/* EN: Record a typed field and defer its slot number if the compiler requested automatic layout.
 * RU: Записать типизированное поле и отложить его номер при автоматической раскладке. */
FVM_Result add_field(Linker &linker, const Block &block, ScriptLink &script, const FVM_ABCTrait &trait,
                     MemberLayout &layout, unsigned long inherited, ClassMember &member,
                     fvm_detail::vector<size_t> &automatic, size_t reserved)
{
    if (trait.id > FVM_AVM2_SLOT_ID_MAX ||
        (trait.id && (trait.id <= inherited || layout.slot_ids.find(trait.id) != layout.slot_ids.end())))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ClassField field;
    field.visibility = member.visibility;
    FVM_Result result = read_slot(block.constants, trait, field.slot);
    if (result == FVM_OK)
    {
        result = resolve_slot_type(linker, block, script, field.slot, reserved);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    member.target = linker.movie.fields.size();
    linker.movie.fields.push_back(field);
    if (trait.id)
    {
        layout.slot_ids[trait.id] = member.target;
        if (trait.id > layout.highest_slot)
        {
            layout.highest_slot = trait.id;
        }
    }
    else
    {
        automatic.push_back(member.target);
    }
    return FVM_OK;
}


/* EN: Resolve the access rule encoded by a verified class trait's QName.
 * RU: Определить правило доступа по QName проверенного члена класса. */
MemberVisibility member_visibility(const Namespace &space, const Name &name)
{
    if (space.kind == FVM_ABC_PRIVATE_NS)
    {
        return PrivateMember;
    }
    if (space.kind == FVM_ABC_STATIC_PROTECTED_NS)
    {
        return StaticProtectedMember;
    }
    return name.public_member ? PublicMember : NamedMember;
}


/* EN: Install a trait in the selected member layout. inherited bounds instance slots.
 * RU: Установить член в выбранной раскладке. inherited ограничивает слоты экземпляра. */
FVM_Result add_member(Linker &linker, const Block &block, ScriptLink &script, size_t owner,
                      const FVM_ABCTrait &trait, bool statics, unsigned long inherited,
                      fvm_detail::vector<size_t> &automatic, size_t reserved)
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
        (statics && (trait.flags & FVM_ABC_TRAIT_OVERRIDE)) ||
        (declaring.interface_type && (kind == SlotBinding || (trait.flags & attributes))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Namespace &space = names.spaces[name.space];
    const FVM_Value &text = block.constants.strings[name.text];
    const TraitKey key = {space.id, text.string, fvm_value_string_size(&text)};
    Class &klass = linker.movie.classes[owner];
    if (!key.length || (space.kind == FVM_ABC_PROTECTED_NS && (statics || space.id != klass.protected_namespace)) ||
        (space.kind == FVM_ABC_STATIC_PROTECTED_NS && !statics) ||
        (klass.interface_type && space.kind != FVM_ABC_NAMESPACE && space.kind != FVM_ABC_PACKAGE_NS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (key.length >= linker.lookup_budget)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.lookup_budget -= key.length + 1;
    MemberLayout &layout = statics ? klass.statics : klass.instance;
    const ClassMember absent = {NoBinding, 0, 0, NamedMember, 0};
    ClassTraits own = {absent, absent};
    const fvm_detail::map<TraitKey, ClassTraits>::const_iterator old = layout.members.find(key);
    if (old != layout.members.end())
    {
        own = old->second;
    }
    const bool setter = kind == SetterBinding;
    ClassMember &side = setter ? own.write : own.read;
    if (side.binding != NoBinding || !compatible_side(kind, setter ? &own.read : &own.write))
    {
        return FVM_INVALID_ARGUMENT;
    }

    ClassMember member = {kind, 0, trait.flags & attributes, member_visibility(space, name), 0};
    FVM_Result result;
    if (kind == SlotBinding)
    {
        result = statics ? FVM_OK : check_override(linker, owner, key, member);
        if (result == FVM_OK)
        {
            result = add_field(linker, block, script, trait, layout, inherited, member, automatic, reserved);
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
        method.static_member = statics;
        result = accessor_signature(linker, block, script, trait.target, kind, reserved);
        if (result == FVM_OK && !statics)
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
        layout.members[key] = own;
    }
    return result;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result link_members(Linker &linker, const Block &block, ScriptLink &script, size_t owner, size_t offset,
                        unsigned long count, bool statics)
{
    const size_t width = sizeof(ClassField) + sizeof(fvm_detail::map<TraitKey, ClassTraits>::entry) +
        sizeof(fvm_detail::map<unsigned long, size_t>::entry) + sizeof(size_t);
    const size_t retained = plan_size(linker.movie);
    if (retained > linker.limit || count > (linker.limit - retained) / width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    linker.movie.class_bytes += count * (width - sizeof(ClassField));
    Class &klass = linker.movie.classes[owner];
    MemberLayout &layout = statics ? klass.statics : klass.instance;
    const ExternalBase base = parent_class(linker.movie, owner);
    const unsigned long inherited = statics || !base.movie ? 0 : base.movie->classes[base.index].instance.highest_slot;
    layout.first_field = linker.movie.fields.size();
    layout.highest_slot = inherited;
    fvm_detail::vector<size_t> automatic;
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_ABCTrait trait;
        FVM_Result result = fvm_abc_read_trait(block.source.data, block.source.size, offset, trait);
        if (result == FVM_OK)
        {
            const size_t reserved = (count - i) * sizeof(ClassField);
            result = add_member(linker, block, script, owner, trait, statics, inherited, automatic, reserved);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    layout.field_count = linker.movie.fields.size() - layout.first_field;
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
        } while (layout.slot_ids.find(id) != layout.slot_ids.end());
        layout.slot_ids[id] = automatic[i];
    }
    if (id > layout.highest_slot)
    {
        layout.highest_slot = id;
    }
    return FVM_OK;
}
}
