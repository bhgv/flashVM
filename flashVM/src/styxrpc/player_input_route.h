/* Copyright (c) 2026 bhgv
 * EN: Select exactly one guest input route at safe movie-owner boundaries.
 * RU: Выбор единственного маршрута ввода гостя на безопасной границе владельца.
 */
#ifndef FVM_PLAYER_INPUT_ROUTE_H
#define FVM_PLAYER_INPUT_ROUTE_H
#include "player_input.h"
#include "player_view.h"


/* EN: Resolve initial launch policy and configure the optional view.
 * A zero selection preserves the explicit legacy --input choice.
 * RU: Выбрать начальный режим и настроить необязательное окно.
 * Нулевой выбор сохраняет явное прежнее --input. */
void fvm_paired_route_init(FVM_PairedInput *input, FVM_PairedView *view);


/* EN: Parse exact counted controller command, without VM calls or waits.
 * Return -1 for unrecognized, 0 for refused, 1 for accepted request.
 * RU: Разобрать точную команду контроллера без вызовов VM и ожиданий.
 * -1 неизвестная команда, 0 отказ, 1 запрос принят. */
int fvm_paired_route_request(FVM_PairedInput *input, const char *bytes, size_t size);


/* EN: Append route and transition state to a fresh .state snapshot.
 * RU: Дописать маршрут и состояние переключения в новый снимок .state. */
int fvm_paired_route_snapshot(const FVM_PairedInput *input, char *bytes, size_t capacity, size_t *used);


/* EN: Apply a requested handover only on a safe owner turn; neither route
 * delivers while the old worker retires or the stopped VM cannot reset.
 * RU: Переключать только на безопасном такте владельца; не доставлять ввод
 * при завершении старого worker или до возможности сброса остановленной VM. */
FVM_Result fvm_paired_route_poll(FVM_PairedInput *, FVM_PairedView *, FVM_StyxRpcPlayback *,
    int *wait_ms, int *changed);

#endif
