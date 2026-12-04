/* Copyright (c) 2026 bhgv
 * EN: Resolve AMF0 aliases in the local movie's existing Object.registerClass environment.
 * RU: Разрешать имена AMF0 в существующей среде Object.registerClass локального фильма.
 */
#include "sol.hpp"
#include "../base_state.hpp"
#include "../constructor_identity.hpp"
#include "../constructor_identity_constants.h"
#include "../../avm1/handlers/class_prototype.hpp"
#include "../../core/numeric_constants.h"
#include "../../core/call_scope.hpp"
#include "../../swf/format_constants.h"

namespace
{


/* EN: Resolve a stored descriptor name with the source version's case policy.
 * RU: Найти сохранённое имя по правилам регистра версии исходного SWF. */
template <class Entries>
typename Entries::const_iterator stored(const Entries &entries, const fvm_detail::string &key,
                                       unsigned int version)
{
    typename Entries::const_iterator entry = entries.find(key);
    if (entry == entries.end() && version && version < FVM_SWF_VERSION_7)
    {
        for (entry = entries.begin(); entry != entries.end(); ++entry)
        {
            if (fvm_avm1_folded_name_equal(entry->first, key))
            {
                return entry;
            }
        }
    }
    return entry;
}


/* EN: Borrow the constructor identity recorded by AVM1. A local constructor
 * value overrides that identity. Virtual slots never run during encoding.
 * RU: Заимствовать идентификатор конструктора AVM1 с учётом собственного
 * значения constructor. Кодирование не вызывает виртуальные свойства. */
FVM_Object *stored_constructor(FVM_Object *object, unsigned int version)
{
    const fvm_detail::string local(FVM_CONSTRUCTOR_IDENTITY_LEGACY_NAME);
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator value = stored(object->properties, local, version);
    if (value != object->properties.end())
    {
        return value->second.type == FVM_VALUE_OBJECT ? value->second.object : 0;
    }
    if (stored(object->accessors, local, version) != object->accessors.end() ||
        stored(object->methods, local, version) != object->methods.end())
    {
        return 0;
    }
    const fvm_detail::string identity(FVM_CONSTRUCTOR_IDENTITY_INTERNAL_NAME);
    unsigned int depth = 0;
    for (FVM_Object *cursor = object; cursor && depth < FVM_PROTOTYPE_MAX_DEPTH; cursor = cursor->prototype, ++depth)
    {
        value = stored(cursor->properties, identity, version);
        if (value != cursor->properties.end())
        {
            return value->second.type == FVM_VALUE_OBJECT ? value->second.object : 0;
        }
    }
    return 0;
}
}

namespace fvm_sol
{


/* EN/RU: See sol.hpp. / См. sol.hpp. */
void index_classes(FVM_Context *context, FVM_Object *registry, unsigned int version, Aliases &aliases)
{
    registry = fvm_base_registry_environment(context, registry, version);
    if (!registry)
    {
        return;
    }
    for (fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator field = registry->properties.begin();
         field != registry->properties.end(); ++field)
    {
        if (field->second.type == FVM_VALUE_OBJECT && field->second.object && field->second.object->owner == context)
        {
            aliases[static_cast<unsigned long>(field->second.object->gc_slot)] = field->first;
        }
    }
}


/* EN/RU: See sol.hpp. / См. sol.hpp. */
const fvm_detail::string *class_alias(FVM_Object *object, const Aliases &aliases, unsigned int version)
{
    if (aliases.empty())
    {
        return 0;
    }
    FVM_Object *constructor = stored_constructor(object, version);
    if (!constructor || constructor->owner != object->owner)
    {
        return 0;
    }
    const Aliases::const_iterator entry = aliases.find(static_cast<unsigned long>(constructor->gc_slot));
    return entry != aliases.end() ? &entry->second : 0;
}


/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Object *attach_class(FVM_Context *context, FVM_Object *instance, FVM_Object *registry, unsigned int version,
                         const fvm_detail::string &name)
{
    if (!registry)
    {
        return 0;
    }
    FVM_Object *constructor = 0;
    const FVM_Result found = fvm_base_registered_class_version(context, registry, name, version, &constructor);
    if (found == FVM_NOT_FOUND)
    {
        return 0;
    }
    require(found == FVM_OK, found);
    FVM_Value prototype;
    FVM_Result result = fvm_avm1_stored_prototype(context, constructor, prototype, version);
    require(result == FVM_OK, result);
    if (prototype.type == FVM_VALUE_OBJECT)
    {
        instance->prototype = prototype.object;
    }
    result = fvm_function_define_constructor(context, instance, constructor, version);
    require(result == FVM_OK, result);
    return constructor;
}

/* [GC:] EN/RU: See sol.hpp. / См. sol.hpp. */
FVM_Result initialize_classes(FVM_Context *context, const Initializers &initializers)
{
    FVM_Result result = FVM_OK;
    for (size_t i = 0; result == FVM_OK && i < initializers.size(); ++i)
    {
        const Initializer &value = initializers[i];
        FVM_Value ignored;
        FVM_CallScope scope(context, value.constructor, value.constructor, value.instance->prototype);
        result = fvm_function_invoke(context, value.constructor, value.instance, 0, 0, &ignored);
    }
    return result;
}

}
