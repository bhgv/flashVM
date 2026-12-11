/* Copyright (c) 2026 bhgv
 * EN: Expose AVM2 class tokens and scalar conversions to the verified call path.
 * RU: Предоставлять токены классов и скалярные преобразования проверенным вызовам AVM2.
 */
#ifndef FVM_AVM2_SCALAR_CLASSES_HPP
#define FVM_AVM2_SCALAR_CLASSES_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Identify an id with a built-in scalar conversion.
 * RU: Проверить, соответствует ли id встроенному преобразованию скаляра. */
bool is_scalar_class(GlobalNative id);


/* EN: Map a core class id to its late type test, or AnyType when unavailable.
 * RU: Сопоставить id базового класса с типом для поздней проверки либо AnyType. */
Type core_class_type(GlobalNative id);


/* EN: Convert the first of count rooted args using id, or return the no-argument value.
 * RU: Преобразовать первый из count удерживаемых args по классу id либо вернуть значение вызова без аргументов. */
FVM_Result convert_scalar_class(FVM_Context *context, GlobalNative id, size_t count,
                                const FVM_Value *args, FVM_Value &out);


/* EN: Classify a supported AVM2 value for typeof as a process-lifetime string.
 * RU: Вернуть строку типа AVM2 для typeof, действительную до завершения процесса. */
const char *value_type_name(const FVM_Value &value);
}
#endif
