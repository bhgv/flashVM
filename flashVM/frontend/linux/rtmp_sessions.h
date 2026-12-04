/* Copyright (c) 2026 bhgv
 * EN: Own Linux RTMP receivers with an SDL worker per application.
 * RU: Управлять приёмниками RTMP в Linux, по одному потоку SDL на приложение.
 */
#ifndef FVM_LINUX_RTMP_SESSIONS_H
#define FVM_LINUX_RTMP_SESSIONS_H /* Private Linux player transport boundary. */

#include "flashvm/avm1_rtmp.h"

typedef struct FVM_DesktopRTMPSessions FVM_DesktopRTMPSessions; /* Owner-side queue and workers. */


/* EN: Allocate a queue borrowing the validated grant and optional PEM bundle until destroy.
 * RU: Создать очередь с заимствованным допуском и необязательным путём к PEM. */
FVM_Result fvm_desktop_rtmp_sessions_create(const char *grant, const char *ca_file, FVM_DesktopRTMPSessions **out);


/* EN: Cancel, join and release all workers after their VM context is destroyed.
 * RU: Отменить, присоединить и освободить потоки после уничтожения контекста VM. */
void fvm_desktop_rtmp_sessions_destroy(FVM_DesktopRTMPSessions *sessions);


/* EN: Implement FVM_AVM1RTMPTransport. Copy the counted name before returning.
 * RU: Реализовать FVM_AVM1RTMPTransport с копированием имени до возврата. */
FVM_Result fvm_desktop_rtmp_sessions_request(const FVM_AVM1RTMPRequest *request, void *userdata);


/* EN: Deliver pending snapshots and report whether workers still require polling.
 * RU: Передать накопленные события и сообщить, нужен ли дальнейший опрос. */
FVM_Result fvm_desktop_rtmp_sessions_poll(FVM_DesktopRTMPSessions *sessions, FVM_Context *context, int *pending);
#endif
