/* Copyright (c) 2026 bhgv
 * EN: Resolve stored names and version flags without allocating or calling script.
 * RU: Выбирать имена и флаги версий без выделения памяти и вызова скрипта.
 */
#ifndef FVM_CORE_PROPERTY_LOOKUP_HPP
#define FVM_CORE_PROPERTY_LOOKUP_HPP /* Guard for the private property-name selector. */
#include "../avm1/scope_keywords.hpp"
#include "property_version_constants.h"


/* EN: Find name in entries for context, falling back to Flash case folding
 * only for SWF4–6. Return the borrowed iterator or end.
 * RU: Найти name в entries контекста с учётом свёртки регистра лишь для
 * SWF4–6. Вернуть заимствованный итератор либо end. */
template <class Entries>
typename Entries::iterator fvm_property_find(FVM_Context *context, Entries &entries, const fvm_detail::string &name)
{
    typename Entries::iterator found = entries.find(name);
    if (found != entries.end() || !context->swf_loaded || context->swf_info.version >= FVM_SWF_VERSION_7)
    {
        return found;
    }
    for (found = entries.begin(); found != entries.end(); ++found)
    {
        if (fvm_avm1_folded_name_equal(found->first, name))
        {
            return found;
        }
    }
    return found;
}


/* EN: Borrow read-only own data, preserving Flash case folding in SWF4–6.
 * RU: Заимствовать собственное значение для чтения с учётом регистра SWF4–6. */
inline const FVM_GCPropertyValues<fvm_detail::string>::entry *fvm_property_data_entry(
    FVM_Context *context, const FVM_GCPropertyValues<fvm_detail::string> &entries, const fvm_detail::string &name)
{
    typedef FVM_GCPropertyValues<fvm_detail::string>::entry Entry;
    const Entry *found = entries.get_entry(name);
    if (found || !context->swf_loaded || context->swf_info.version >= FVM_SWF_VERSION_7)
    {
        return found;
    }
    for (const Entry *entry = entries.read_entries(); entry; entry = entry->next)
    {
        if (fvm_avm1_folded_name_equal(entry->first, name))
        {
            return entry;
        }
    }
    return 0;
}


/* EN: Borrow the value of a visible candidate; caller checks flags if needed.
 * RU: Заимствовать значение найденного имени. Флаги при необходимости проверяет вызывающий. */
inline const FVM_Value *fvm_property_data(
    FVM_Context *context, const FVM_GCPropertyValues<fvm_detail::string> &entries, const fvm_detail::string &name)
{
    const FVM_GCPropertyValues<fvm_detail::string>::entry *entry = fvm_property_data_entry(context, entries, name);
    return entry ? &entry->second : 0;
}


/* EN: Select the loaded context's AVM1 exclusion mask. AVM2 services use the
 * last AVM1 generation even when a newer container calls the native bridge.
 * RU: Выбрать маску AVM1 загруженного контекста. Для сервисов AVM2 действует
 * последнее поколение AVM1, включая вызовы из новых версий контейнера. */
inline unsigned int fvm_property_visibility_mask(FVM_Context *context)
{
    if (!context->swf_loaded)
    {
        return 0;
    }
    if (context->swf_info.version >= FVM_SWF_VERSION_8)
    {
        return FVM_PROPERTY_HIDE_SWF8;
    }
    unsigned int mask = FVM_PROPERTY_HIDE_SWF4;
    switch (context->swf_info.version)
    {
    case FVM_SWF_VERSION_5:
        mask = FVM_PROPERTY_HIDE_SWF5;
        break;
    case FVM_SWF_VERSION_6:
        mask = FVM_PROPERTY_HIDE_SWF6;
        break;
    case FVM_SWF_VERSION_7:
        mask = FVM_PROPERTY_HIDE_SWF7;
        break;
    default:
        break;
    }
    return mask;
}


/* EN: Check read/getter visibility, leaving own membership and raw-data enumeration intact.
 * RU: Проверить видимость имени объекта при чтении, сохранив перечисление. */
inline bool fvm_property_available(FVM_Context *context, FVM_Object *object, const fvm_detail::string &name)
{
    const unsigned int mask = fvm_property_visibility_mask(context);
    if (!mask)
    {
        return true;
    }
    fvm_detail::map<fvm_detail::string, unsigned int>::iterator flags =
        fvm_property_find(context, object->attributes, name);
    return flags == object->attributes.end() || !(flags->second & mask);
}


/* EN: Numeric index keys are exact ASCII and need no allocating string conversion.
 * RU: Сверить числовой ключ объекта в ASCII без выделения памяти. */
inline bool fvm_property_available(FVM_Context *context, FVM_Object *object, const char *name)
{
    const unsigned int mask = fvm_property_visibility_mask(context);
    if (!mask)
    {
        return true;
    }
    const size_t size = std::strlen(name);
    for (fvm_detail::map<fvm_detail::string, unsigned int>::iterator flags = object->attributes.begin();
         flags != object->attributes.end();
         ++flags)
    {
        if (flags->first.size() == size && !std::memcmp(flags->first.data(), name, size))
        {
            return !(flags->second & mask);
        }
    }
    return true;
}


/* EN: Clear version bits only after writable own data has been successfully committed.
 * RU: Снять биты версии имени объекта только после успешной записи. */
inline void fvm_property_clear_versions(FVM_Context *context, FVM_Object *object, const fvm_detail::string &name)
{
    if (!context->swf_loaded)
    {
        return;
    }
    fvm_detail::map<fvm_detail::string, unsigned int>::iterator flags =
        fvm_property_find(context, object->attributes, name);
    if (flags != object->attributes.end())
    {
        flags->second &= ~FVM_PROPERTY_AVM1_VERSION_MASK;
        if (!flags->second)
        {
            object->attributes.erase(flags->first);
        }
    }
}


/* EN: Exact native keys clear version bits after a commit without allocating temporary names.
 * RU: Для точного ключа объекта снять биты версии без временных строк. */
inline void fvm_property_clear_versions(FVM_Context *context, FVM_Object *object, const char *name)
{
    if (!context->swf_loaded)
    {
        return;
    }
    const size_t size = std::strlen(name);
    for (fvm_detail::map<fvm_detail::string, unsigned int>::iterator flags = object->attributes.begin();
         flags != object->attributes.end();
         ++flags)
    {
        if (flags->first.size() == size && !std::memcmp(flags->first.data(), name, size))
        {
            flags->second &= ~FVM_PROPERTY_AVM1_VERSION_MASK;
            if (!flags->second)
            {
                object->attributes.erase(flags->first);
            }
            return;
        }
    }
}


/* EN: Preserve the stored own spelling before mutation invalidates iterators.
 * Return true for a match. The caller owns name and handles copy failure.
 * RU: Сохранить исходное имя до изменения объекта. Вернуть true при совпадении.
 * Вызывающий владеет name и обрабатывает ошибку копирования. */
inline bool fvm_property_select_own_name(FVM_Context *context, FVM_Object *object, fvm_detail::string &name)
{
    if (!context->swf_loaded || context->swf_info.version >= FVM_SWF_VERSION_7)
    {
        return false;
    }
    const FVM_GCPropertyValues<fvm_detail::string>::entry *data =
        fvm_property_data_entry(context, object->properties, name);
    if (data)
    {
        name = data->first;
        return true;
    }
    fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::iterator accessor =
        fvm_property_find(context, object->accessors, name);
    if (accessor != object->accessors.end())
    {
        name = accessor->first;
        return true;
    }
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator method =
        fvm_property_find(context, object->methods, name);
    if (method == object->methods.end())
    {
        return false;
    }
    name = method->first;
    return true;
}
#endif
