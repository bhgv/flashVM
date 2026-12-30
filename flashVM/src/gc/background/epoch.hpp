/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish audited writes while a copied graph is being built.
 * RU: Публиковать проверенные записи при построении копии графа.
 */
#ifndef FVM_GC_EPOCH_HPP
#define FVM_GC_EPOCH_HPP /* Private reference write barrier. */
#include "flashvm/value.h"


/* [GC:] EN: Before publishing value from an already rooted operand in context,
 * retain its targets in the draft. Once submitted all such targets are covered
 * by the copied roots or edges. On memory pressure or an overfull log revoke
 * the exact certificate. The guest write can proceed in either case.
 * RU: Перед записью удерживаемого операнда value добавить его ссылки в черновик
 * context. После отправки такие ссылки уже покрыты копией корней и рёбер.
 * При нехватке памяти или переполнении журнала отозвать допуск к точной приёмке.
 * Гостевая запись может продолжиться в обоих случаях. */
void fvm_gc_background_store(FVM_Context *context, const FVM_Value &value);


/* [GC:] EN: Allocate one object from a verified empty-literal instruction.
 * The caller may initialize its prototype from an existing context root.
 * Once the reserved tail is full, revoke the certificate before allocating.
 * RU: Выделить объект для проверенного пустого литерала. Можно задать
 * прототип из существующего корня. Если резерв хвоста исчерпан, отозвать допуск. */
extern "C" FVM_Result fvm_gc_create_newborn(FVM_Context *context, FVM_Object **out);
#endif
