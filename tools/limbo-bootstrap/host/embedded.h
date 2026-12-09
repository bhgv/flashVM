/* Copyright (c) 2026 bhgv
 * EN: Byte-only interface to the embedded full NC64 compiler.
 * RU: Байтовый интерфейс встроенного полного компилятора NC64.
 */
#ifndef LIMBO_EMBEDDED_H
#define LIMBO_EMBEDDED_H
#include "workspace_io.h"

typedef uint32_t (*LimboEmbeddedRead)(void *owner, const char *path, unsigned char *data);
typedef int (*LimboEmbeddedCancelled)(void *owner);

typedef struct LimboEmbeddedResult
{
    unsigned char *image;     /* Independently owned Dis bytecode, or NULL. */
    unsigned char *symbols;   /* Independently owned symbol map, or NULL. */
    size_t image_size;        /* Exact Dis byte count. */
    size_t symbols_size;      /* Exact symbol map byte count. */
    int line;                 /* One-based line of the first located error. */
    long offset;              /* Exact byte offset, or -1 for a line-level error. */
    char path[LIMBO_WORKSPACE_PATH]; /* Logical name of the first located error. */
    char note[512];           /* First located diagnostic without its prefix. */
    char log[512];            /* Bounded driver diagnostics. */
} LimboEmbeddedResult;

enum
{
    LimboEmbeddedOk,          /* The result owns both complete artifacts. */
    LimboEmbeddedSource,      /* The frontend or semantic checker rejected the source. */
    LimboEmbeddedResource,    /* Out of memory, result limit or unsupported input operation. */
    LimboEmbeddedBackend,     /* The trusted compiler reported a fatal error. */
    LimboEmbeddedStopped     /* The caller cancelled the build. */
};


/* EN: Compile a virtual path. Read supplies at most 2 MiB in caller-provided
 * storage and returns a length or a LIMBO_WORKSPACE_* status. Owner and path
 * are borrowed. On success the caller frees the two result buffers with free.
 * RU: Собрать виртуальный путь. Read передаёт до 2 МиБ в выданный буфер
 * и возвращает длину или LIMBO_WORKSPACE_*. Owner и path заимствованы.
 * При успехе вызывающий освобождает массивы результата через free. */
int limbo_embedded_compile(const char *path, int optimize, int script, LimboEmbeddedRead read,
    LimboEmbeddedCancelled cancelled, void *owner, LimboEmbeddedResult *result);
#endif
