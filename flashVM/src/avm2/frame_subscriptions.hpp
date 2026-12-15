/* Copyright (c) 2026 bhgv
 * [GC:] EN: Index AS3 frame broadcast receivers without pinning the display tree.
 * RU: Индексировать получателей кадровой рассылки AS3 без закрепления дерева сцены.
 */
#ifndef FVM_AVM2_FRAME_SUBSCRIPTIONS_HPP
#define FVM_AVM2_FRAME_SUBSCRIPTIONS_HPP
#include "loader_state.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Register target for a direct frame event. The private listener
 * table owns the registration, which observes target weakly.
 * RU: Зарегистрировать target для прямого кадрового события. Записью владеет
 * закрытая таблица слушателей, а ссылка на target остаётся слабой. */
FVM_Result register_frame_subscription(FVM_Object &target, FVM_Object &table, LoaderEvent id);


/* [GC:] EN: Remove id from table's frame registration after its last listener.
 * RU: Удалить id из кадровой подписки table после снятия последнего слушателя. */
void unregister_frame_subscription(FVM_Object &table, LoaderEvent id);


/* [GC:] EN: Append the live receivers for id, newest first. A supplied set
 * limits the snapshot to the advanced display subtree. Caller roots out.
 * RU: Добавить живые цели id от новых подписок к старым. Переданное множество
 * ограничивает снимок продвигаемым поддеревом. Вызывающий удерживает out. */
FVM_Result collect_frame_subscribers(FVM_Context &context, LoaderEvent id,
                                     const fvm_detail::map<size_t, bool> *within,
                                     fvm_detail::vector<FVM_Value> &out, FVM_ExecutionWorkScope &work);
}
#endif
