/* Copyright (c) 2026 bhgv
 * EN: Keep the AS3 painter order independently of native placement keys.
 * RU: Хранить порядок отрисовки AS3 отдельно от нативных глубин размещения.
 */
#ifndef FVM_MOVIECLIP_ORDER_HPP
#define FVM_MOVIECLIP_ORDER_HPP
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"

class FVM_ExecutionWorkScope; /* Caller's budget and cancellation state. */

namespace fvm_scene_order
{
typedef fvm_detail::vector<unsigned long> Order; /* Placement keys from bottom to top. */


/* EN: Sort the captured keys and apply the table's optional permutation.
 * Return whether effective order differs from depth order in changed, when supplied.
 * RU: Отсортировать ключи снимка и применить перестановку таблицы.
 * При наличии changed указать отличие порядка от естественных глубин. */
FVM_Result sort(const FVM_Object &table, const fvm_movieclip_storage::Slots &slots, Order &order,
                FVM_ExecutionWorkScope &work, bool *changed = 0);


/* EN: Collect the table's live keys into an empty order vector and sort it.
 * RU: Собрать ключи таблицы в пустой вектор и отсортировать его. */
FVM_Result read(const FVM_Object &table, Order &order, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Prepare an order record for staged table fields under the caller's native guard.
 * RU: Подготовить запись порядка для карты таблицы под нативным барьером вызывающего. */
FVM_Result stage(FVM_Context *context, const Order &order, fvm_movieclip_storage::Properties &fields,
                 FVM_ExecutionWorkScope &work);


/* EN: Put the member at from into its final index to, preserving the intervening order.
 * RU: Перенести элемент from на итоговую позицию to, сохранив порядок остальных. */
FVM_Result move(Order &order, size_t from, size_t to, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Publish a same-container order change without changing placement slots.
 * RU: Установить порядок в одном контейнере без изменения глубин размещения. */
FVM_Result publish(FVM_Object &table, const Order &order, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Move a published child from one painter index to another, preserving
 * native depth and sharing work. The table owns the existing child slots.
 * RU: Перенести опубликованного потомка между индексами отрисовки, сохранив
 * глубину и общий бюджет work. Слотами потомков владеет table. */
FVM_Result reorder(FVM_Object &table, Order &order, size_t from, size_t to, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Attach or transfer child and place it at index in the destination order.
 * Borrow a validated destination table and current order. bind_name exposes the
 * child by its script name. placement, when supplied, selects an unused native slot.
 * An error preserves both parents.
 * RU: Присоединить или перенести потомка на index в контейнер. Использовать
 * проверенную таблицу и текущий порядок. bind_name открывает доступ по имени
 * в новом контейнере. Если передан placement, использовать указанный свободный нативный слот.
 * При ошибке оба родителя сохраняются. */
FVM_Result attach(FVM_Object &container, FVM_Object &table, FVM_Object &child, Order &order, size_t index,
                  FVM_ExecutionWorkScope &work, bool bind_name = true, const unsigned long *placement = 0);
}
#endif
