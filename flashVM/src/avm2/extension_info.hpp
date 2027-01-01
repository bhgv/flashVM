/* Copyright (c) 2027 bhgv
 * EN: Shared caller gate and sealed AIR ExtensionInfo traits.
 * RU: Общий допуск вызывающего и закрытый набор свойств AIR ExtensionInfo.
 */
#ifndef FVM_AVM2_EXTENSION_INFO_HPP
#define FVM_AVM2_EXTENSION_INFO_HPP /* Include guard / Защита заголовка. */
#include "air_permissions.hpp"

namespace fvm_avm2
{
/* EN: Even an extracted method must be used from AIR 50 or later.
 * RU: Даже извлечённый метод требует вызывающий фильм AIR 50 или новее. */
inline bool extension_info_admitted(FVM_Context *context)
{
    const FVM_AVM2Movie *caller = context ? fvm_avm2_domain_plan(context->avm2_calling_movie) : 0;
    return caller && caller->swf_version >= fvm_air::Air50Header && fvm_air::retained(caller->swf_version);
}


/* EN: Exact public keys including the bound activation method.
 * RU: Точные открытые имена, включая связанный метод запуска. */
inline bool extension_info_member(const FVM_Value &key)
{
    return core_name(key, "extensionID") || core_name(key, "versionNumber") ||
        core_name(key, "isLoaded") || core_name(key, "isDynamic") ||
        core_name(key, "inAppDescriptor") || core_name(key, "name") ||
        core_name(key, "description") || core_name(key, "copyright") || core_name(key, "load");
}
}
#endif
