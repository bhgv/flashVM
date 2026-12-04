/* Copyright (c) 2026 bhgv
 * EN: Opt-in CURL worker for numeric-loopback RTMP media.
 * RU: Дополнительный поток CURL для медиа RTMP на числовом loopback.
 */
#ifndef FVM_DESKTOP_RTMP_H
#define FVM_DESKTOP_RTMP_H /* Private RTMP worker entrypoints. */

#include "transfer.h"

#define FVM_DESKTOP_RTMP_MAX_FLV_BYTES (16UL * 1024UL * 1024UL) /* Matches the retained FLV body limit. */

/* EN: Report whether the linked CURL can receive RTMP on a worker.
 * RU: Сообщить о поддержке RTMP в рабочем потоке подключённой библиотекой CURL. */
int fvm_desktop_rtmp_supported(void);

/* EN: Read an admitted absolute RTMP play URL into the counted FLV sink.
 * base is unused. userdata is the borrowed validated grant, or null for loopback.
 * Control and write are borrowed through return.
 * RU: Прочитать допустимый абсолютный RTMP-адрес в приёмник FLV. base
 * не используется. userdata содержит разрешённый адрес либо null для loopback.
 * Control и write заимствованы до возврата. */
FVM_Result fvm_desktop_rtmp_transfer(const char *reference, const char *base, FVM_DesktopWrite write,
    void *sink, char *resolved, size_t capacity, const FVM_NetControl *control, void *userdata);

#endif
