/* Copyright (c) 2026 bhgv
 * EN: Select the language floor for active AVM1 functions.
 * RU: Выбирать минимальную версию языка для активных функций AVM1.
 */
#ifndef FVM_AVM1_FUNCTION_VERSION_HPP
#define FVM_AVM1_FUNCTION_VERSION_HPP /* Version helper guard. */
#include "../core/runtime.hpp"


/* EN: Loaded SWF 4 functions use SWF 5 semantics. Keep the actual movie
 * version available for format checks and host queries.
 * RU: Функции загруженного SWF 4 используют семантику SWF 5. Версия
 * фильма остаётся доступной для проверки формата и запросов хоста. */
inline unsigned int fvm_avm1_function_version(const FVM_Context *context)
{
    const unsigned int version = context->swf_info.version;
    if (context->script_callee && version < FVM_SWF_VERSION_5)
    {
        return FVM_SWF_VERSION_5;
    }
    return version;
}

#endif
