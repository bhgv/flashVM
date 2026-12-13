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


/* EN: Report whether target's current table is registered for id.
 * RU: Проверить, зарегистрирована ли текущая таблица target для id. */
bool frame_subscribed(FVM_Object &target, LoaderEvent id);


/* [GC:] EN: Append the registered receivers for id outside the scheduled set,
 * in registration order. Caller roots out. This runs on the owner thread.
 * RU: Добавить зарегистрированных получателей id вне scheduled в порядке
 * подписки. Вызывающий удерживает out. Выполняется в потоке владельца. */
FVM_Result append_frame_subscribers(FVM_Context &context, LoaderEvent id,
                                    const fvm_detail::map<size_t, bool> &scheduled,
                                    fvm_detail::vector<FVM_Value> &out, FVM_ExecutionWorkScope &work);
}
#endif
