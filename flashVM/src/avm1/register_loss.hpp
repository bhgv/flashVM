/* Copyright (c) 2027 bhgv
 * [GC:] EN: Charge possible AVM1 register-reference loss at the actual store.
 * RU: Учитывать возможную потерю ссылки регистра AVM1 при самой записи.
 */
#ifndef FVM_AVM1_REGISTER_LOSS_HPP
#define FVM_AVM1_REGISTER_LOSS_HPP
#include "../core/runtime.hpp"
#include "../gc/common/reference_pages.hpp"

/* [GC:] EN: Owner-thread mutation only; identical references/scalars create no debt.
 * RU: Только запись владельца; та же ссылка и скаляры не создают долг. */
inline void fvm_avm1_register_store(FVM_Context *context, FVM_Value &slot, const FVM_Value &value)
{
    fvm_gc_note_loss(context->gc_background.loss_debt, slot, &value);
    slot = value;
}
#endif
