/* Copyright (c) 2026 bhgv
 * EN: Own-data access for sampled shared Array and Object graphs.
 * RU: Доступ к собственным данным общих графов Array и Object.
 */
#ifndef FVM_NAMED_MEMBER_DATA_HPP
#define FVM_NAMED_MEMBER_DATA_HPP
#include "../core/runtime.hpp"


/* EN: Check whether value exposes ordinary own data through a named cell.
 * RU: Проверить доступность обычных собственных данных value через ячейку. */
bool fvm_named_plain_container(const FVM_Value &value);


/* EN: Look up key on object without callbacks. Absent data yields undefined in out.
 * RU: Найти key в object без колбэков. Если данных нет, выдать undefined в out. */
FVM_Result fvm_named_read_member(FVM_Context *context, FVM_Object *object, const fvm_detail::string &key,
    FVM_Value *out);


/* EN: Write value at key in a rooted private object, or return a refusal.
 * RU: Записать value по key в удержанном частном object либо вернуть отказ. */
FVM_Result fvm_named_write_member(FVM_Context *context, FVM_Object *object, const fvm_detail::string &key,
    const FVM_Value &value);
#endif
