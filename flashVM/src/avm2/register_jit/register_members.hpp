/* Copyright (c) 2026 bhgv
 * [GC:] EN: Borrow member storage for a verified native region while its activation owns the receivers.
 * RU: Заимствовать хранилище членов для машинного участка, пока кадр удерживает получателей.
 */
#ifndef FVM_AVM2_REGISTER_MEMBERS_HPP
#define FVM_AVM2_REGISTER_MEMBERS_HPP
#include "register_loop.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{


/* [GC:] EN: A field resolved at entry; the activation retains its owner through the leaf.
 * RU: Поле, разрешённое на входе. Кадр удерживает его владельца до выхода. */
struct RegisterBoundField
{
    FVM_Value *value; /* Borrowed slot or read-only numeric default. */
    size_t actual;    /* Exact class in the current movie. */
};


/* [GC:] EN: Verify count serialized call bindings against live rooted locals.
 * RU: Сверить count сохранённых привязок вызовов по живым локальным корням. */
bool bind_register_calls(Script &script, const FVM_Value *locals, const unsigned char *records, size_t count);


/* [GC:] EN: Bind fields and verify virtual callees against rooted frame locals.
 * The caller has already checked budgets, tracing and collector state.
 * RU: Связать поля и проверить виртуальные методы по удерживаемым локальным слотам.
 * Вызывающий код уже проверил бюджет, трассировку и состояние сборщика. */
bool bind_register_members(Script &script, const FVM_Value *locals, const unsigned char *records,
                           const RegisterLoopHeader &header, RegisterBoundField *fields);
}
#endif
#endif
