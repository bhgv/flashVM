/* Copyright (c) 2026 bhgv
 * EN: Representable complete Styx message sizes, including the header.
 * RU: Представимые размеры полного сообщения Styx вместе с заголовком.
 */
#ifndef STYX_MSIZE_H
#define STYX_MSIZE_H

#include <limits.h>

#define STYX_MIN_MSIZE 256U /* Minimum version offer and initial client buffer in bytes. */
#define STYX_MAX_MSIZE ((unsigned int)INT_MAX) /* Positive byte count supported by host Styx I/O. */

#endif
