/* Copyright (c) 2026 bhgv
 * EN: Validate the default loopback and explicitly granted RTMP address forms.
 * RU: Проверить адреса RTMP для loopback и явного разрешения хоста.
 */
#ifndef FVM_RTMP_URI_H
#define FVM_RTMP_URI_H /* Private RTMP admission rules shared by VM and host. */

#include <stddef.h>

#define FVM_RTMP_SEGMENT_MAX 127U /* Maximum application or stream name bytes. */
#define FVM_RTMP_HOST_MAX 253U    /* Maximum DNS name bytes without a trailing dot. */
#define FVM_RTMP_LABEL_MAX 63U    /* Maximum bytes in one DNS label. */
#define FVM_RTMP_URI_MAX 522U     /* Scheme, host, port and two path segments. */
#define FVM_RTMP_PORT_MIN 1024U   /* Minimum admitted unprivileged port. */
#define FVM_RTMP_PORT_MAX 65535U  /* Highest TCP port representable by the RTMP provider. */

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Borrow validated authority and application slices from a counted URL.
 * RU: Заимствовать проверенный адрес узла и имя приложения из URL. */
typedef struct FVM_RTMPAddress
{
    const char *host; /* Host bytes, excluding IPv6 brackets. */
    size_t host_size; /* Count of host bytes. */
    const char *app; /* First application byte. */
    size_t app_size; /* Count of application bytes. */
    unsigned int port; /* Explicit unprivileged TCP port. */
    int tls; /* The scheme is rtmps. */
    int ipv6; /* An IPv6 literal rather than a DNS name or IPv4 address. */
} FVM_RTMPAddress;

/* EN: Check a counted application/stream segment borrowed for the call.
 * RU: Проверить заимствованное имя приложения или потока заданной длины. */
int fvm_rtmp_segment(const char *text, size_t count);

/* EN: Check a counted numeric-loopback URI with one application segment and,
 * if media is nonzero, a separate stream segment. No port or path is inferred.
 * RU: Проверить RTMP-адрес на числовом loopback с приложением и, при ненулевом
 * media, отдельным именем потока. Порт и путь задаются явно. */
int fvm_rtmp_uri(const char *text, size_t count, int media);

/* EN: Validate an explicit RTMP(S) application with DNS, IPv4 or bracketed IPv6.
 * RU: Проверить явный адрес RTMP(S) с DNS, IPv4 либо IPv6 в скобках. */
int fvm_rtmp_endpoint(const char *text, size_t count);

/* EN: Validate an application URL and borrow its slices in out on success.
 * RU: Проверить адрес приложения и заполнить out заимствованными диапазонами. */
int fvm_rtmp_address(const char *text, size_t count, FVM_RTMPAddress *out);

/* EN: Check a counted application or stream against a validated endpoint.
 * A null endpoint selects the legacy numeric IPv4 loopback grant.
 * RU: Проверить адрес приложения или потока по разрешённому адресу endpoint.
 * При null используется прежний допуск числового IPv4 loopback. */
int fvm_rtmp_target(const char *text, size_t count, int media, const char *endpoint);

#ifdef __cplusplus
}
#endif
#endif
