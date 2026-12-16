/* Copyright (c) 2026 bhgv
 * [GC:] EN: Link typed activation members and allocate their shared lexical storage.
 * RU: Связывать типизированные члены активации и создавать их общее лексическое хранилище.
 */
#include "library_values.hpp"
#include "activation_slots.hpp"
#include "domain_resource.hpp"
#include "instance.hpp"
#include "external_classes.hpp"
#include "prepare.hpp"
#include "../core/object_root_scope.hpp"
#include "../capi/table_index_binding.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
enum CaptureSlot
{
    CaptureLayout, /* Method or catch scope layout in the retained movie. */
    CaptureFirst  /* First value slot following private metadata. */
};


/* EN: Locate the stored value. The following index holds its optional isolation flag.
 * RU: Найти сохранённое значение. Следующий индекс хранит необязательный признак изоляции. */
size_t capture_value_key(size_t slot)
{
    return CaptureFirst + slot * 2U;
}
}


/* EN/RU: See prepare.hpp. / См. prepare.hpp. */
FVM_Result read_activation_traits(Linker &linker, const Block &block, ScriptLink &script,
                                  const FVM_ABCBody &body, Method &method)
{
    typedef fvm_detail::map<TraitKey, bool> NamesSeen;
    typedef fvm_detail::map<unsigned long, bool> IDs;
    FVM_AVM2Movie &movie = linker.movie;
    const size_t width = sizeof(FVM_ABCTrait) + sizeof(NamesSeen::entry) + sizeof(IDs::entry);
    if (body.trait_count > linker.limit / width || !linker.charge(body.trait_count * width))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t retained = plan_size(movie);
    if (retained > linker.limit || body.trait_count > (linker.limit - retained) / sizeof(ActivationSlot))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<FVM_ABCTrait> traits(body.trait_count);
    IDs ids;
    size_t cursor = body.traits;
    for (size_t i = 0; i < traits.size(); ++i)
    {
        FVM_ABCTrait &trait = traits[i];
        const FVM_Result result = fvm_abc_read_trait(block.source.data, block.source.size, cursor, trait);
        if (result != FVM_OK)
        {
            return result;
        }
        const unsigned int kind = trait.flags & FVM_ABC_TRAIT_KIND_MASK;
        if ((kind != FVM_ABC_TRAIT_SLOT && kind != FVM_ABC_TRAIT_CONST) ||
            (trait.flags & ~(FVM_ABC_TRAIT_KIND_MASK | FVM_ABC_TRAIT_METADATA)))
        {
            return FVM_UNSUPPORTED;
        }
        if (trait.id)
        {
            if (ids.find(trait.id) != ids.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            ids[trait.id] = true;
        }
    }
    NamesSeen names;
    unsigned long automatic = 1;
    method.activation = movie.activation_slots.size();
    method.activation_count = traits.size();
    for (size_t i = 0; i < traits.size(); ++i)
    {
        const FVM_ABCTrait &trait = traits[i];
        const Names &pool = block.constants.names;
        if (!trait.name || trait.name >= pool.values.size())
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Name &name = pool.values[trait.name];
        if (!name.qualified || !name.text)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Value &text = block.constants.strings[name.text];
        const TraitKey key = {pool.spaces[name.space].id, text.string, fvm_value_string_size(&text)};
        if (!key.length || key.length >= linker.lookup_budget)
        {
            return key.length ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
        }
        linker.lookup_budget -= key.length + 1;
        if (names.find(key) != names.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        names[key] = true;
        ActivationSlot field;
        field.name = key;
        if (!trait.id)
        {
            while (ids.find(automatic) != ids.end())
            {
                ++automatic;
            }
        }
        field.id = trait.id ? trait.id : automatic++;
        FVM_Result result = read_slot(block.constants, trait, field.slot);
        if (result == FVM_OK)
        {
            const size_t reserved = (traits.size() - i) * sizeof(ActivationSlot);
            result = resolve_slot_type(linker, block, script, field.slot, reserved);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        movie.activation_slots.push_back(field);
    }
    linker.limit += body.trait_count * width;
    return FVM_OK;
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
bool activation_scope(const FVM_AVM2Movie &movie, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == movie.owner &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_ACTIVATION &&
        value.object->resource_result.object == movie.resource;
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
size_t capture_layout(const FVM_Object *scope)
{
    return static_cast<size_t>(scope->indexed.find(CaptureLayout)->second.number);
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
void capture_slots(const FVM_AVM2Movie &movie, size_t layout, size_t &first, size_t &end)
{
    if (layout < movie.methods.size())
    {
        const Method &method = movie.methods[layout];
        first = method.activation;
        end = first + method.activation_count;
        return;
    }
    const ExceptionHandler &handler = movie.handlers[layout - movie.methods.size()];
    first = handler.slot == FVM_AVM2_NO_SLOT ? 0 : handler.slot;
    end = handler.slot == FVM_AVM2_NO_SLOT ? 0 : first + 1;
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
const FVM_Value *stored_capture(const FVM_Object *scope, size_t slot)
{
    const Slots::const_iterator stored = scope->indexed.find(capture_value_key(slot));
    return stored == scope->indexed.end() ? 0 : &stored->second;
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
bool isolated_capture(const FVM_Object *scope, size_t slot)
{
    return scope->indexed.find(capture_value_key(slot) + 1U) != scope->indexed.end();
}


/* [GC:] EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
void store_capture(FVM_Object *scope, size_t slot, const FVM_Value &value, bool isolated)
{
    const size_t key = capture_value_key(slot);
    scope->indexed[key] = value;
    if (isolated)
    {
        fvm_value_boolean(&scope->indexed[key + 1U], true);
    }
    else
    {
        scope->indexed.erase(key + 1U);
    }
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
FVM_Result create_activation_scope(FVM_AVM2Movie &movie, size_t layout, FVM_Object *&out)
{
    FVM_Object *scope = 0;
    const FVM_Result result = fvm_object_create(movie.owner, &scope);
    if (result != FVM_OK)
    {
        return result;
    }
    scope->resource_kind = FVM_RESOURCE_AVM2_ACTIVATION;
    scope->resource_result = object(movie.resource);
    scope->resource_result_valid = true;
    scope->indexed[CaptureLayout] = number(static_cast<double>(layout));
    out = scope;
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::new_activation()
{
    FVM_Object *scope = 0;
    const FVM_Result result = create_activation_scope(script_.movie, &method_ - script_.movie.methods.begin(), scope);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script_.context, scope);
    for (size_t i = method_.activation; i < method_.activation + method_.activation_count; ++i)
    {
        const FVM_Result cost = script_.work.step();
        if (cost != FVM_OK)
        {
            return cost;
        }
        const Slot &field = script_.movie.activation_slots[i].slot;
        if (field.initialized)
        {
            FVM_Value value = field.initial;
            FVM_Result initialized = field.namespace_initial ? namespace_constant(script_.context, value) : FVM_OK;
            if (initialized == FVM_OK)
            {
                initialized = fvm_native_result(script_.context,
                    coerce_linked(script_.movie, value, field.type, field.value_class), &value);
            }
            if (initialized != FVM_OK)
            {
                return initialized;
            }
            store_capture(scope, i, value);
        }
    }
    stack_.push_back(object(scope));
    return FVM_OK;
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
FVM_Result activation_slot(Script &script, FVM_Object *scope, size_t id, const Property *name, size_t &slot)
{
    const FVM_AVM2Movie &movie = script.movie;
    size_t first, end;
    capture_slots(movie, capture_layout(scope), first, end);
    slot = FVM_AVM2_NO_SLOT;
    for (size_t i = first; i < end; ++i)
    {
        const ActivationSlot &field = movie.activation_slots[i];
        const FVM_Result field_cost = script.work.step();
        if (field_cost != FVM_OK)
        {
            return field_cost;
        }
        if (!name && field.id == id)
        {
            slot = i;
            return FVM_OK;
        }
        for (size_t candidate = 0; name && candidate < name->name_count; ++candidate)
        {
            const FVM_Result name_cost = script.work.step();
            if (name_cost != FVM_OK)
            {
                return name_cost;
            }
            if (field.name == movie.member_names[name->names + candidate])
            {
                if (slot != FVM_AVM2_NO_SLOT && slot != i)
                {
                    return FVM_ERROR;
                }
                slot = i;
            }
        }
    }
    return slot == FVM_AVM2_NO_SLOT ? FVM_NOT_FOUND : FVM_OK;
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
FVM_Result read_capture(const FVM_AVM2Movie &movie, FVM_Object *scope, size_t slot, FVM_Value &out)
{
    if (isolated_capture(scope, slot))
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_Value *stored = stored_capture(scope, slot);
    if (stored)
    {
        return fvm_table_read_entry(movie.owner, scope, *stored, &out);
    }
    out = movie.activation_slots[slot].slot.initial;
    return FVM_OK;
}


/* EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
FVM_Result write_capture(Script &script, FVM_Object *scope, size_t slot, const FVM_Value &value, bool init)
{
    const FVM_AVM2Movie &movie = script.movie;
    const Slot &field = movie.activation_slots[slot].slot;
    const size_t key = capture_value_key(slot);
    if (field.constant && (!init || field.initialized || scope->indexed.find(key) != scope->indexed.end()))
    {
        return FVM_ERROR;
    }
    FVM_Value converted = value;
    const FVM_Result result = coerce_slot(script, field, converted);
    if (result == FVM_OK)
    {
        const FVM_Value *stored = stored_capture(scope, slot);
        FVM_Object *holder = stored ? fvm_table_index_binding(*stored) : 0;
        if (holder)
        {
            FVM_ObjectRootScope retained(script.context, holder);
            return fvm_object_set(script.context, holder, FVM_TABLE_INDEX_VALUE, &converted);
        }
        store_capture(scope, slot, converted);
    }
    return result;
}


/* [GC:] EN/RU: See activation_slots.hpp. / См. activation_slots.hpp. */
FVM_Result capture_activation_ref(FVM_Context *context, FVM_Object &scope, const FVM_Value &name, FVM_Value &out)
{
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(scope.resource_result.object);
    if (!movie || name.type != FVM_VALUE_STRING || fvm_validate_value(context, &name) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope retained(context, &scope);
    const TraitKey key = {movie->public_namespace, name.string, fvm_value_string_size(&name)};
    FVM_ExecutionWorkScope work(context);
    size_t first, end;
    capture_slots(*movie, capture_layout(&scope), first, end);
    for (size_t slot = first; slot < end; ++slot)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        const ActivationSlot &member = movie->activation_slots[slot];
        if (!(member.name == key))
        {
            continue;
        }
        if (member.slot.constant || isolated_capture(&scope, slot))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!stored_capture(&scope, slot))
        {
            store_capture(&scope, slot, member.slot.initial);
        }
        return capture_activation_index(*movie, scope, capture_value_key(slot), slot, out);
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::fixed_slot(const Instruction &ins)
{
    const bool read = ins.opcode == GetSlot || ins.opcode == GetGlobalSlot;
    const bool explicit_receiver = ins.opcode == GetSlot || ins.opcode == SetSlot;
    const size_t used = static_cast<size_t>(explicit_receiver) + static_cast<size_t>(!read);
    const size_t first = stack_.size() - used;
    FVM_Value value;
    fvm_value_undefined(&value);
    FVM_Result result = FVM_OK;
    const size_t klass = explicit_receiver ? class_index(script_.movie, stack_[first]) : FVM_AVM2_NO_CLASS;
    const Instance target = explicit_receiver && klass == FVM_AVM2_NO_CLASS ?
        instance(script_.movie, stack_[first]) : Instance();
    if (target.storage || klass != FVM_AVM2_NO_CLASS)
    {
        const unsigned long id = static_cast<unsigned long>(ins.index);
        size_t slot = FVM_AVM2_NO_SLOT;
        if (klass != FVM_AVM2_NO_CLASS)
        {
            slot = static_slot(script_.movie, klass, method_.lexical_class, id);
        }
        else
        {
            slot = typed_instance_slot(script_.movie, target.index, method_.lexical_class, id);
        }
        if (slot == FVM_AVM2_NO_SLOT && target.storage)
        {
            const ForeignSlot inherited = foreign_instance_slot(script_.movie, target.index, id);
            if (!inherited.movie)
            {
                return FVM_ERROR;
            }
            const Instance base = instance(*inherited.movie, stack_[first]);
            if (!base.storage)
            {
                return FVM_ERROR;
            }
            if (read)
            {
                result = read_field(*inherited.movie, base.storage, inherited.index, value);
            }
            else
            {
                FVM_Object *root = 0;
                result = fvm_movieclip_storage::private_object(inherited.movie->library, "root", root);
                if (result == FVM_OK)
                {
                    Script declaring(script_.context, *inherited.movie, inherited.movie->classes[base.index].entry,
                                     root, script_.work);
                    result = set_field(declaring, base.storage, inherited.index, stack_.back(), false);
                }
            }
        }
        else if (slot == FVM_AVM2_NO_SLOT)
        {
            return FVM_ERROR;
        }
        else
        {
            FVM_Object *storage = target.storage ? target.storage : stack_[first].object;
            result = read ? read_field(script_.movie, storage, slot, value) :
                set_field(script_, storage, slot, stack_.back(), false);
        }
    }
    else if (explicit_receiver && activation_scope(script_.movie, stack_[first]))
    {
        FVM_Object *scope = stack_[first].object;
        size_t slot;
        result = activation_slot(script_, scope, ins.index, 0, slot);
        if (result == FVM_OK)
        {
            if (read)
            {
                result = read_capture(script_.movie, scope, slot, value);
            }
            else
            {
                result = write_capture(script_, scope, slot, stack_.back(), false);
            }
        }
    }
    else
    {
        const size_t slot = explicit_receiver ? ins.arguments : ins.index;
        if (explicit_receiver && (slot == FVM_AVM2_NO_SLOT || !script_.owns(stack_[first])))
        {
            return FVM_ERROR;
        }
        if (read)
        {
            result = script_.get(slot, value);
        }
        else
        {
            result = script_.set(slot, stack_.back(), false);
        }
    }
    if (result == FVM_OK)
    {
        stack_.resize(first);
        if (read)
        {
            stack_.push_back(value);
        }
    }
    return result;
}
}
