/* Copyright (c) 2026 bhgv
 * EN: Validate a bounded numeric-loopback RTMP application or play URI.
 * RU: Проверить ограниченный RTMP-адрес приложения или потока на loopback.
 */
#ifndef FVM_RTMP_URI_H
#define FVM_RTMP_URI_H /* Private RTMP admission rules shared by VM and host. */

#include <stddef.h>

#define FVM_RTMP_SEGMENT_MAX 127U /* Maximum application or stream name bytes. */
#define FVM_RTMP_URI_MAX 284U     /* Maximum validated application and play URI bytes. */
#define FVM_RTMP_PORT_MIN 1024U   /* Minimum admitted unprivileged loopback port. */
#define FVM_RTMP_PORT_MAX 65535U  /* Highest TCP port representable by the RTMP provider. */

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Check a counted application/stream segment borrowed for the call.
 * RU: Проверить заимствованное имя приложения или потока заданной длины. */
int fvm_rtmp_segment(const char *text, size_t count);

/* EN: Check a counted numeric-loopback URI with one application segment and,
 * if media is nonzero, a separate stream segment. No port or path is inferred.
 * RU: Проверить RTMP-адрес на числовом loopback с приложением и, при ненулевом
 * media, отдельным именем потока. Порт и путь задаются явно. */
int fvm_rtmp_uri(const char *text, size_t count, int media);

#ifdef __cplusplus
}
#endif
#endif
