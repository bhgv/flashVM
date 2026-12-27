/* Copyright (c) 2026 bhgv
 * EN: Resolve AMF3 object-vector aliases through the context's class registry.
 * RU: Разрешать псевдонимы объектных Vector AMF3 через реестр классов контекста.
 */
#include "vector_amf.hpp"
#include "library_services.hpp"
#include "loader.hpp"
#include "../core/string_internal.hpp"
#include "../standard/movieclip_storage.hpp"


namespace fvm_avm2
{


/* EN/RU: See vector_amf.hpp. / См. vector_amf.hpp. */
FVM_Result vector_amf_alias(Script &script, Type type, FVM_Value &name)
{
    if (type == VectorAnyType)
    {
        return fvm_value_string(&name, "*");
    }
    const GlobalNative element = type == VectorStringType ? NativeString : NativeObject;
    FVM_Object *registry = class_aliases(script.context);
    if (registry)
    {
        const fvm_movieclip_storage::Properties &entries = registry->properties;
        for (fvm_movieclip_storage::Properties::const_iterator i = entries.begin(); i != entries.end(); ++i)
        {
            const FVM_Result status = script.work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            /* EN: Reserved wildcard is never an element class alias.
             * RU: Зарезервированный * не является псевдонимом класса элементов. */
            if (!i->first.empty() && !(i->first.size() == 1 && i->first[0] == '*') &&
                builtin_class_id(script.context, i->second) == element)
            {
                return fvm_value_string_bytes(&name, i->first.data(), i->first.size());
            }
        }
    }
    return fvm_value_string(&name, "");
}


/* EN/RU: See vector_amf.hpp. / См. vector_amf.hpp. */
FVM_Result vector_amf_type(Script &script, const FVM_Value &name, Type &type)
{
    const size_t size = fvm_string_size(name);
    if (!size)
    {
        type = VectorObjectType;
        return FVM_OK;
    }
    if (size == 1 && name.string[0] == '*')
    {
        type = VectorAnyType;
        return FVM_OK;
    }
    FVM_Object *registry = class_aliases(script.context);
    if (registry)
    {
        const fvm_detail::string alias(name.string, size);
        const fvm_movieclip_storage::Properties::const_iterator found = registry->properties.find(alias);
        if (found != registry->properties.end())
        {
            switch (builtin_class_id(script.context, found->second))
            {
            case NativeString:
                type = VectorStringType;
                return FVM_OK;
            case NativeObject:
                type = VectorObjectType;
                return FVM_OK;
            default:
                break;
            }
        }
    }
    /* EN: Keep the existing explicit rejection of unknown or unsupported aliases.
     * RU: Сохранять явный отказ для неизвестных и неподдерживаемых псевдонимов. */
    return FVM_UNSUPPORTED;
}
}
