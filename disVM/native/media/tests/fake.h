/* Copyright (c) 2026 bhgv
 * EN: Deterministic aligned PCM oracle for stream and wire tests.
 * RU: Детерминированный PCM-оракул выровненных кадров для тестов.
 */
#ifndef DVM_MEDIA_FAKE_H
#define DVM_MEDIA_FAKE_H

#include "pcm.h"


/* EN: Counters for tests only; one thread per direction, read after join.
 * RU: Счётчики тестов; один поток на направление, чтение после join. */
typedef struct FakePcm
{
    size_t read_bytes;       /* Total bytes captured. */
    size_t written_bytes;    /* Total matching bytes submitted. */
    unsigned opened;         /* Successful opens, owner only. */
    unsigned closed;         /* Successful closes, owner only. */
    unsigned fail_send;      /* Refuse the next backend send. */
    unsigned cancel_capture; /* Wait for cancellation after the first capture block. */
    unsigned cancelled;      /* Backend observed cancellation. */
} FakePcm;

extern const DvmPcmDriver fake_pcm; /* Independent fake handle per open. */

#endif
