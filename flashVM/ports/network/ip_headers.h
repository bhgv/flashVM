/* Copyright (c) 2026 bhgv
 * EN: Include native IP declarations in strict C89 port modules.
 * RU: Подключать системные IP-объявления в модулях порта C89.
 */
#ifndef FVM_PORT_IP_HEADERS_H
#define FVM_PORT_IP_HEADERS_H

/* Bionic kernel headers use the C99 spelling even for C89 callers. */
#if defined(__ANDROID__) && !defined(__cplusplus) && !defined(inline)
#define inline __inline__
#define FVM_ANDROID_IP_INLINE_COMPAT 1
#endif

#include <netinet/in.h>
#include <arpa/inet.h>

#ifdef FVM_ANDROID_IP_INLINE_COMPAT
#undef inline
#undef FVM_ANDROID_IP_INLINE_COMPAT
#endif

#endif
