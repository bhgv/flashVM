/* Copyright (c) 2026 bhgv
 * EN: Resolve native package functions through the same call and binding paths.
 * RU: Разрешать нативные функции пакетов общими путями вызова и привязки.
 */
#ifndef FVM_AVM2_GLOBAL_FUNCTIONS_HPP
#define FVM_AVM2_GLOBAL_FUNCTIONS_HPP
#include "names.hpp"

namespace fvm_avm2
{
class Script; /* Lexical domain for first-class functions. */

/* EN: Recognize an approved global or package function token.
 * RU: Определить маркер поддерживаемой глобальной или пакетной функции. */
bool global_function(GlobalNative id);

/* EN: Look up a callable by the local name of an already authenticated binding.
 * RU: Найти функцию по короткому имени уже проверенной привязки. */
GlobalNative bound_global_function(const FVM_Value &name);

/* [GC:] EN: Bind the function to the requesting script and return its Function value.
 * RU: Связать функцию с запрашивающим скриптом и вернуть её значение Function. */
FVM_Result bind_global_function(Script &script, GlobalNative id, FVM_Value &out);
}
#endif
