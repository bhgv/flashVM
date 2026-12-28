/* Copyright (c) 2026 bhgv
 * EN: Resolve feature admission against the active movie, not the receiver's origin.
 * RU: Разрешать возможности по активному фильму, а не происхождению получателя.
 */
#ifndef FVM_AVM2_CALLER_API_LEVEL_HPP
#define FVM_AVM2_CALLER_API_LEVEL_HPP
#include "activation.hpp"
#include "builtin_version.hpp"
#include "domain_resource.hpp"

namespace fvm_avm2
{


/* EN: Use the active calling plan; outside a guest activation use the explicitly
 * supplied SWF version and owner's profile. Null owner is never admitted.
 * RU: Использовать активный план вызова; вне кадра гостя взять явно заданную
 * версию SWF и профиль владельца. Без владельца допуск запрещён. */
inline bool caller_api_at_least(FVM_Context *context, FVM_AVM2ApiProfile level, unsigned int version = 0)
{
    if (!context)
    {
        return false;
    }
    const FVM_AVM2Movie *caller = fvm_avm2_domain_plan(context->avm2_calling_movie);
    return caller ?
        native_api_level(caller->swf_version, caller->api_profile) >= level :
        native_api_level(version, context->avm2_api_profile) >= level;
}


/* EN: Legacy FP11.0 gate, unchanged for existing callers.
 * RU: Прежний допуск FP11.0, без изменений для текущих вызовов. */
inline bool caller_fp11(FVM_Context *context, unsigned int version = 0)
{
    return caller_api_at_least(context, FVM_AVM2_API_FP11_0, version);
}
}
#endif
