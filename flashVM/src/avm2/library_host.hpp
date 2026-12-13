/* Copyright (c) 2026 bhgv
 * EN: Native properties and actions of Player 9 host library classes.
 * RU: Нативные свойства и действия системных классов библиотеки Player 9.
 */
#ifndef FVM_AVM2_LIBRARY_HOST_HPP
#define FVM_AVM2_LIBRARY_HOST_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
/* EN: Read a host property and recognize supported static methods.
 * RU: Прочитать системное свойство и распознать поддерживаемый статический метод. */
FVM_Result read_host_member(FVM_Context *context, GlobalNative id, const FVM_Value &name, FVM_Value &out);
size_t host_method_arity(GlobalNative id, const FVM_Value &name);
}
#endif
