/* Copyright (c) 2026 bhgv
 * EN: Shared AIR permission trait names, status constants and caller gate.
 * RU: Общие имена свойств разрешений AIR, константы и допуск вызывающего.
 */
#ifndef FVM_AVM2_AIR_PERMISSIONS_HPP
#define FVM_AVM2_AIR_PERMISSIONS_HPP /* Include guard / Защита заголовка. */
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "payload_events.hpp"

namespace fvm_avm2
{

/* EN: Only an already admitted calling AIR domain can see these traits.
 * RU: Эти свойства видны только вызывающему домену уже допущенного AIR. */
inline bool air_permissions_admitted(FVM_Context *context)
{
    const FVM_AVM2Movie *caller = context ? fvm_avm2_domain_plan(context->avm2_calling_movie) : 0;
    return caller && fvm_air::retained(caller->swf_version);
}


/* EN: Test the exact static permissionStatus name on the two capture classes.
 * RU: Проверить точное статическое имя permissionStatus у двух классов захвата. */
inline bool capture_permission_trait(GlobalNative id, const FVM_Value &key)
{
    return (id == NativeCamera || id == NativeMicrophone) && core_name(key, "permissionStatus");
}


/* EN: Borrow the immutable status spelling for an exact constant key, or null.
 * RU: Вернуть постоянную строку состояния для точного имени или null. */
inline const char *permission_status_constant(const FVM_Value &key)
{
    const char *const keys[] = {"DENIED", "GRANTED", "ONLY_WHEN_IN_USE", "UNKNOWN"};
    const char *const values[] = {"denied", "granted", "onlyWhenInUse", "unknown"};
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); ++i)
    {
        if (core_name(key, keys[i]))
        {
            return values[i];
        }
    }
    return 0;
}


/* EN: Recognize permission traits without accessing devices or allocating values.
 * RU: Распознать свойства разрешений без доступа к устройствам и выделения значений. */
inline bool air_permission_trait(GlobalNative id, const FVM_Value &key)
{
    return capture_permission_trait(id, key) ||
        (id == NativePermissionStatus && permission_status_constant(key)) ||
        (id == NativePermissionEvent && core_name(key, "PERMISSION_STATUS"));
}


/* EN: Identify the added read-only payload without resolving the caller's class.
 * RU: Определить добавленное поле только для чтения без поиска класса вызывающего. */
inline bool air_permission_event_value(const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object &&
        payload_event_id(*value.object) == NativePermissionEvent;
}


/* EN: Identify both static and instance permission traits for membership.
 * RU: Определить статические и экземплярные трейты разрешений для проверки наличия. */
inline bool air_permission_member(GlobalNative id, const FVM_Value &value, const FVM_Value &key)
{
    return air_permission_trait(id, key) ||
        (air_permission_event_value(value) && core_name(key, "status"));
}
}
#endif
