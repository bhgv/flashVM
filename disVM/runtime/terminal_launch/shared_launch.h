/* Copyright (c) 2026 bhgv
 * EN: Controller wake and hosted request dispatch on a persistent reverse Styx session.
 * RU: Пробуждение контроллера и обработка запуска по постоянной обратной сессии Styx.
 */
#ifndef DVM_SHARED_LAUNCH_H
#define DVM_SHARED_LAUNCH_H
#include <stddef.h>

struct DVM_LaunchHandoff;
struct DVM_Provider;
struct DVM_LaunchCompletion;

#define DVM_SHARED_LAUNCH_WAKE 2 /* Native readiness, without a launch ticket. */


/* EN: Wake the hosted listener for presentation work while its session is pinned.
 * RU: Разбудить принимающего владельца для работы с предъявлением при удержанной сессии. */
void dvm_terminal_wake_shared_launch(void);

/* EN: Retire the exclusive consumer's upload scope and report an actual transport closure.
 * RU: Снять область загрузок единственного получателя и сообщить о закрытии транспорта. */
int dvm_terminal_retire_shared_launch(void);


/* EN: Wait outside heap admission. Fill the borrowed buffers only for an admitted ticket,
 * return zero after session retirement, -1 on invalid request or DVM_SHARED_LAUNCH_WAKE for host work.
 * RU: Ждать вне допуска к куче. Заполнить буферы для принятого билета, вернуть 0 после закрытия,
 * -1 при неверном запросе либо DVM_SHARED_LAUNCH_WAKE для работы контроллера. */
int dvm_terminal_take_shared_launch(struct DVM_LaunchHandoff *, unsigned char *,
    const char **, struct DVM_Provider **, struct DVM_LaunchCompletion *, size_t *, const char **);

#endif
