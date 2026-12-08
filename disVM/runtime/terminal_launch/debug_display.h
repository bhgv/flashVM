/* Copyright (c) 2026 bhgv
 * EN: Delegate only playback clock commands for the mounted Dis program's display.
 * RU: Делегировать только управление тактированием плеера программы Dis.
 */
#ifndef DVM_DEBUG_DISPLAY_H
#define DVM_DEBUG_DISPLAY_H

struct StyxClient; /* Exact forward session owned by the mounted launcher. */


/* EN: Set the borrowed display client before starting the debug transport and clear it after join.
 * RU: Задать заимствованного клиента до запуска отладочного транспорта и снять после завершения. */
void dvm_debug_display_set(struct StyxClient *client);


/* EN: Return whether the host delegated its presentation clock to the debugger.
 * RU: Вернуть признак делегирования тактирования плеера отладчику. */
int dvm_debug_display_ready(void);


/* EN: Send pause or start on the delegated client with a bounded wait. Returns its acknowledgement.
 * RU: Передать pause или start клиенту с ограниченным ожиданием и вернуть подтверждение. */
int dvm_debug_display_clock(int running);

#endif
