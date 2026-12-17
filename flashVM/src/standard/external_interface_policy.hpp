/* Copyright (c) 2026 bhgv
 * EN: Share the AS3 container exception preference with native callback delivery.
 * RU: Согласовать обработку исключений AS3 с доставкой вызовов контейнера.
 */
#ifndef FVM_EXTERNAL_INTERFACE_POLICY_HPP
#define FVM_EXTERNAL_INTERFACE_POLICY_HPP
#include "../core/runtime.hpp"

#define FVM_EXTERNAL_MARSHALL_KEY "_avm2ExternalMarshallExceptions" /* Context-owned AS3 preference. */


/* EN: Report the AS3 preference without reading a script property or invoking a getter.
 * RU: Прочитать настройку AS3 без обращения к свойствам скрипта и вызова геттера. */
inline bool fvm_external_marshall_exceptions(const FVM_Context *context)
{
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator setting =
        context->global->properties.find(FVM_EXTERNAL_MARSHALL_KEY);
    return setting != context->global->properties.end() && setting->second.type == FVM_VALUE_BOOLEAN &&
        setting->second.boolean;
}
#endif
