/* Copyright (c) 2026 bhgv
 * EN: Own-data access for sampled shared Array and Object graphs.
 * RU: Доступ к собственным данным общих графов Array и Object.
 */
#ifndef FVM_NAMED_MEMBER_DATA_HPP
#define FVM_NAMED_MEMBER_DATA_HPP
#include "../core/runtime.hpp"
#include "styxrpc/named_cell.h"


/* EN: An owned selector. Unspecified keys use ordinary AS member coercion.
 * RU: Ключ во владении. По умолчанию действует обычное приведение ключей AS. */
struct FVM_NamedMemberKey
{
    fvm_detail::string name; /* Counted text for NAME and LEGACY. */
    unsigned kind;          /* Wire key domain. */
    uint32_t index;         /* Numeric selector when kind is INDEX. */

    /* EN: Start with an empty legacy name. / RU: Создать пустой прежний ключ. */
    FVM_NamedMemberKey() : kind(STYXRPC_CELL_PATH_LEGACY), index(0) {}
};


/* EN: Copy a counted property or valid numeric graph index from an evaluated operand.
 * RU: Скопировать строковый ключ с длиной или допустимый индекс из вычисленного операнда. */
bool fvm_named_member_key(const FVM_Value &value, FVM_NamedMemberKey &key);


/* EN: Copy the captured reference's terminal selector without evaluating it again.
 * RU: Скопировать последний ключ захваченной ссылки без повторного вычисления. */
FVM_NamedMemberKey fvm_named_member_ref_key(const FVM_Object &ref);


/* EN: Expose key as a wire record borrowing its counted name.
 * RU: Выдать запись протокола, заимствующую строку из key. */
StyxRpcCellPathKey fvm_named_member_wire_key(const FVM_NamedMemberKey &key);


/* EN: Check whether value is an ordinary Array, Object or hybrid table node.
 * RU: Проверить, что value — обычный узел Array, Object или гибридная таблица. */
bool fvm_named_plain_container(const FVM_Value &value);


/* EN: Look up key on object without callbacks. Absent data yields undefined in out.
 * RU: Найти key в object без колбэков. Если данных нет, выдать undefined в out. */
FVM_Result fvm_named_read_member(FVM_Context *context, FVM_Object *object, const FVM_NamedMemberKey &key,
    FVM_Value *out);


/* EN: Write value at key in a rooted private object, or return a refusal.
 * RU: Записать value по key в удержанном частном object либо вернуть отказ. */
FVM_Result fvm_named_write_member(FVM_Context *context, FVM_Object *object, const FVM_NamedMemberKey &key,
    const FVM_Value &value);


/* EN: Remove only the selected own slot, keeping Array length unchanged.
 * RU: Удалить только выбранный собственный слот, сохранив длину Array. */
bool fvm_named_delete_member(FVM_Object &object, const FVM_NamedMemberKey &key);


/* EN: Encode borrowed keys and token into one owned frame for free on success.
 * RU: Закодировать заимствованные ключи и жетон. При успехе освободить кадр через free. */
FVM_Result fvm_named_path_frame(const void *token, const StyxRpcCellPathKey *keys, size_t count,
    unsigned char **frame, size_t *size);
#endif
