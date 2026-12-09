/* Copyright (c) 2026 bhgv
 * EN: Private job ownership, virtual streams and a bounded compiler heap.
 * RU: Внутреннее состояние задания, виртуальные потоки и ограниченная куча.
 */
#ifndef LIMBO_EMBEDDED_INTERNAL_H
#define LIMBO_EMBEDDED_INTERNAL_H
#include "embedded.h"
#include <setjmp.h>
#include <sys/types.h>

enum { EmbeddedFileCount = 128 }; /* Bounds simultaneous Biobuf handles. */

typedef struct LimboEmbeddedBuffer
{
    unsigned char *bytes; /* Job-heap storage. */
    size_t size;          /* Written or snapshotted bytes. */
    size_t capacity;      /* Allocated storage. */
    size_t position;      /* Current read or write position. */
    int product;          /* Output slot plus one, or zero for an owned input. */
} LimboEmbeddedBuffer;

typedef union LimboEmbeddedAllocation LimboEmbeddedAllocation;

typedef struct LimboEmbeddedJob
{
    LimboEmbeddedRead read;              /* Borrowed namespace read callback. */
    LimboEmbeddedCancelled cancelled;    /* Borrowed cancellation check. */
    void *owner;                         /* Passed to the callbacks. */
    LimboEmbeddedResult *result;          /* Caller-owned result, borrowed during compilation. */
    jmp_buf exit;                         /* Returns failures and CLI completion to the native caller. */
    unsigned char *suspended;             /* Copy of compiler globals across namespace callbacks. */
    LimboEmbeddedAllocation *allocated;   /* All live arena blocks, freed on normal or abnormal exit. */
    size_t allocation_size;              /* Current total job-heap bytes. */
    size_t log_size;                     /* Published prefix of the bounded driver log. */
    int status;                          /* Exit status to publish after recovering the driver. */
    LimboEmbeddedBuffer files[EmbeddedFileCount]; /* Private Biobuf descriptors. */
    LimboEmbeddedBuffer products[2];       /* Dis bytecode and symbols after their streams close. */
} LimboEmbeddedJob;

extern __thread LimboEmbeddedJob *limbo_embedded_job; /* Active compiler on this thread. */

void *__real_malloc(size_t);
void __real_free(void *);
void limbo_embedded_release_heap(void);
void limbo_embedded_stop(int);
uint32_t limbo_embedded_read(const char *, unsigned char *);
int limbo_embedded_file(const unsigned char *, size_t, int);
void limbo_embedded_diagnostic(const char *, int, long, const char *);
#endif
