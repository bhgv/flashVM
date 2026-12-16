/* Copyright (c) 2026 bhgv
 * EN: Resolve declared globals without publishing unregistered scripts.
 * RU: Разрешать объявленные глобалы без публикации ещё не видимых скриптов.
 */
#include "runtime_globals.hpp"
#include "bound_method.hpp"
#include "domain_resource.hpp"
#include "runtime_traits.hpp"
#include "script.hpp"
#include "host_bindings.hpp"
#include "../core/value_compare.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See runtime_globals.hpp. / См. runtime_globals.hpp. */
FVM_Result read_global(Script &script, const Property &binding, FVM_Value &out)
{
    if (binding.binding == SlotBinding || binding.binding == ClassBinding)
    {
        return script.get(binding.target, out);
    }
    if (binding.binding == NoBinding)
    {
        return script.read_class(binding.native, out);
    }
    if (binding.binding == MethodBinding)
    {
        return bind_method(script, binding.target, script.global(), out);
    }
    return FVM_UNSUPPORTED;
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
bool ScriptTraitKey::operator==(const ScriptTraitKey &other) const
{
    return block == other.block && name == other.name;
}


/* EN/RU: See initializer.hpp. / См. initializer.hpp. */
unsigned long hash_key(const ScriptTraitKey &key)
{
    return hash_key(key.name) ^ fvm_detail::hash_key(static_cast<unsigned long>(key.block));
}


/* EN/RU: See runtime_globals.hpp. / См. runtime_globals.hpp. */
size_t global_entry(const Script &script, const FVM_Value &receiver)
{
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.object->owner != script.context)
    {
        return FVM_AVM2_NO_ENTRY;
    }
    const fvm_detail::map<uintptr_t, size_t> &owners = script.movie.global_owners;
    const fvm_detail::map<uintptr_t, size_t>::const_iterator found =
        owners.find(reinterpret_cast<uintptr_t>(receiver.object));
    return found == owners.end() ? FVM_AVM2_NO_ENTRY : found->second;
}


namespace
{


/* EN: Borrow one exported trait from the verified movie while its plan remains live.
 * RU: Получить экспортированный трейт, пока удерживается план проверенного фильма. */
const Property *visible_export(const FVM_AVM2Movie &movie, const TraitKey &key)
{
    const fvm_detail::map<TraitKey, Property>::const_iterator exported = movie.exported_traits.find(key);
    return exported != movie.exported_traits.end() && exported->second.entry < movie.visible ? &exported->second : 0;
}


/* EN: Look up one exact namespace, preferring the lexical declaration.
 * RU: Найти одно точное пространство, отдавая приоритет лексическому объявлению. */
const Property *definition(const Script &script, size_t entry, const TraitKey &key)
{
    const FVM_AVM2Movie &movie = script.movie;
    const ScriptTraitKey local = {movie.entries[script.index].block, key};
    const fvm_detail::map<ScriptTraitKey, Property>::const_iterator lexical = movie.script_traits.find(local);
    if (lexical != movie.script_traits.end() && lexical->second.entry < movie.visible &&
        (entry == FVM_AVM2_NO_ENTRY || lexical->second.entry == entry))
    {
        return &lexical->second;
    }
    const Property *exported = visible_export(movie, key);
    return exported && (entry == FVM_AVM2_NO_ENTRY || exported->entry == entry) ? exported : 0;
}


/* EN: Keep a unique matching declaration. Charge the exact name probe before lookup.
 * RU: Сохранить единственное совпадение. Учесть поиск точного имени в бюджете. */
FVM_Result candidate(Script &script, size_t entry, const TraitKey &key, const Property *&out)
{
    const FVM_Result budget = script.work.step();
    if (budget != FVM_OK)
    {
        return budget;
    }
    const Property *found = definition(script, entry, key);
    if (!found)
    {
        return FVM_OK;
    }
    if (out && out != found)
    {
        return raise_error(script.context, NativeReferenceError, "Ambiguous script definition",
                           FVM_AVM2_AMBIGUOUS_BINDING_ERROR);
    }
    out = found;
    return FVM_OK;
}
}


/* EN/RU: See runtime_globals.hpp. / См. runtime_globals.hpp. */
FVM_Result public_global_trait(FVM_ExecutionWorkScope &work, const FVM_AVM2Movie &movie, const FVM_Value &package,
                               const FVM_Value &local, const Property *&out)
{
    const FVM_Result step = work.step();
    out = 0;
    if (step != FVM_OK)
    {
        return step;
    }
    TraitKey key = {movie.public_namespace, local.string, fvm_value_string_size(&local)};
    if (!fvm_value_string_size(&package))
    {
        out = visible_export(movie, key);
        return FVM_OK;
    }
    const fvm_detail::map<size_t, FVM_Value> &uris = movie.proxy_uris;
    for (fvm_detail::map<size_t, FVM_Value>::const_iterator i = uris.begin(); i != uris.end(); ++i)
    {
        const FVM_Result budget = work.step();
        if (budget != FVM_OK)
        {
            return budget;
        }
        if (fvm_values_strict_equal(i->second, package))
        {
            key.space = i->first;
            out = visible_export(movie, key);
            if (out)
            {
                break;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: See runtime_globals.hpp. / См. runtime_globals.hpp. */
FVM_AVM2Movie *external_global_plan(const Script &script, const Property &binding, const FVM_Value &receiver)
{
    if (!application_import(binding) || receiver.type != FVM_VALUE_OBJECT || !receiver.object ||
        receiver.object->owner != script.context || !receiver.object->resource_result_valid ||
        receiver.object->resource_result.type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(receiver.object->resource_result.object);
    const uintptr_t address = reinterpret_cast<uintptr_t>(receiver.object);
    return plan && plan != &script.movie && plan->global_owners.find(address) != plan->global_owners.end() ? plan : 0;
}


/* [GC:] EN: Resolve an exact export owned by receiver and its declaring movie root.
 * RU: Найти точный экспорт получателя и корень объявившего его фильма. */
static FVM_Result package_receiver(Script &script, const Property &binding, const FVM_Value &receiver,
                                    FVM_AVM2Movie &plan, const Property *&target, FVM_Object *&root)
{
    FVM_Result result = public_global_trait(script.work, plan, binding.xml_name.uri, binding.xml_name.local, target);
    if (result != FVM_OK || !target)
    {
        return result == FVM_OK ? FVM_NOT_FOUND : result;
    }
    const fvm_detail::map<uintptr_t, size_t>::const_iterator owner =
        plan.global_owners.find(reinterpret_cast<uintptr_t>(receiver.object));
    if (owner == plan.global_owners.end() || owner->second != target->entry)
    {
        return FVM_NOT_FOUND;
    }
    return fvm_movieclip_storage::private_object(plan.library, "root", root);
}


/* [GC:] EN/RU: See runtime_globals.hpp. / См. runtime_globals.hpp. */
FVM_Result read_package_global(Script &script, const Property &binding, const FVM_Value &receiver,
                               FVM_AVM2Movie &plan, FVM_Value &out)
{
    const Property *target = 0;
    FVM_Object *root = 0;
    const FVM_Result result = package_receiver(script, binding, receiver, plan, target, root);
    if (result != FVM_OK)
    {
        return result;
    }
    Script owner(script.context, plan, target->entry, root, script.work);
    if (target->binding == SlotBinding || target->binding == ClassBinding)
    {
        return owner.get(target->target, out);
    }
    return target->binding == MethodBinding ? bind_method(owner, target->target, receiver, out) : FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See runtime_globals.hpp. / См. runtime_globals.hpp. */
FVM_Result write_package_global(Script &script, const Property &binding, const FVM_Value &receiver,
                                 FVM_AVM2Movie &plan, const FVM_Value &value, bool init)
{
    const Property *target = 0;
    FVM_Object *root = 0;
    const FVM_Result result = package_receiver(script, binding, receiver, plan, target, root);
    if (result != FVM_OK)
    {
        return result;
    }
    if (init || target->binding != SlotBinding || plan.slots[plan.entries[target->entry].slots + target->target].constant)
    {
        return raise_error(script.context, NativeReferenceError, "Cannot write read-only property", FVM_AVM2_READ_ONLY_ERROR);
    }
    Script owner(script.context, plan, target->entry, root, script.work);
    return owner.set(target->target, value, false);
}


/* EN/RU: See runtime_globals.hpp. / См. runtime_globals.hpp. */
FVM_Result runtime_global_trait(Script &script, size_t entry, const Property *set,
                                const XmlName &name, const Property *&out)
{
    out = 0;
    if (name.attribute || name.protected_namespace || name.local.type != FVM_VALUE_STRING || name.uri.type == FVM_VALUE_NULL)
    {
        return FVM_OK;
    }
    const FVM_AVM2Movie &movie = script.movie;
    TraitKey key = {movie.public_namespace, name.local.string, fvm_value_string_size(&name.local)};
    if (set)
    {
        for (size_t i = 0; i < set->name_count; ++i)
        {
            key.space = movie.member_names[set->names + i].space;
            const FVM_Result result = candidate(script, entry, key, out);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        return FVM_OK;
    }
    if (runtime_public_name(name, 0))
    {
        return candidate(script, entry, key, out);
    }
    const fvm_detail::map<size_t, FVM_Value> &uris = movie.proxy_uris;
    for (fvm_detail::map<size_t, FVM_Value>::const_iterator i = uris.begin(); i != uris.end(); ++i)
    {
        const FVM_Result budget = script.work.step();
        if (budget != FVM_OK)
        {
            return budget;
        }
        if (fvm_values_strict_equal(i->second, name.uri))
        {
            key.space = i->first;
            const FVM_Result result = candidate(script, entry, key, out);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}
}
