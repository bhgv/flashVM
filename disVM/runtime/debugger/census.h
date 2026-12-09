/* Copyright (c) 2026 bhgv
 * EN: Temporary bounded GC-map census of one retained continuation's reachable graph.
 * RU: Временный bounded GC-map census reachable graph одного retained continuation.
 */
#ifndef DVM_DEBUG_CENSUS_H
#define DVM_DEBUG_CENSUS_H
#include "disvm/range_access.h"

#define CENSUS_NODES 256      /* Native scratch exists only during an explicit query. */
#define CENSUS_FIELDS 384     /* Includes root slots and traversed managed edges. */
#define CENSUS_MAP_BYTES 4096 /* Bound scanning even maps containing no references. */


/* EN/RU: Query-owned scratch; guards keep incoming strong edges live until release.
 * Query-owned scratch; guards удерживают incoming strong edges до release. */
typedef struct DebugCensus
{
    DVM_RangeAccess access;      /* One shared guard set; never stored after the query. */
    void *nodes[CENSUS_NODES];   /* Borrowed payloads under guarded incoming edges. */
    unsigned int index[512];     /* Deduplicate cycles/aliases, index+1 in open hash. */
    unsigned int count;          /* Unique currently guarded objects. */
    unsigned int fields;         /* Total guarded root/edge cells processed. */
    unsigned int maps;           /* Descriptor bytes visited, including zero maps. */
    unsigned int roots;          /* Nonempty strong root occurrences, including aliases. */
    unsigned int frames;         /* All allocated GC stack frames, including prepared/native frames. */
    unsigned long frame_bytes;   /* Frame body extents, excluding unused stack capacity. */
    unsigned long bytes;         /* Sum pool capacity including Heap headers, not requested payload/RSS. */
    unsigned int kinds[7];       /* Array/string/list/channel/modlink/record/opaque objects. */
    unsigned long kind_bytes[7]; /* Capacity bytes in the corresponding categories. */
    unsigned int flags;          /* 1 complete;2 limit;4 contention;8 invalid;16 opaque GC callback. */
    unsigned int parent;         /* Watch: current owner identity, zero while visiting the frame. */
    int (*edge)(struct DebugCensus *, const void *, unsigned int, unsigned int); /* Optional copied edge sink. */
    int (*array)(struct DebugCensus *, const Array *); /* Optional projection of owning scalar arrays. */
    void *client;                /* Borrowed edge sink state throughout one query. */
} DebugCensus;


/* [GC:] EN: Extend the query's existing nonblocking read guards.
 * RU: Расширить набор неблокирующих защит чтения текущего запроса. */
int dvm_debug_census_guard(DebugCensus *census, void *address, size_t size);


/* [GC:] EN: Traverse a node already held through a guarded incoming reference.
 * RU: Обойти узел, удерживаемый защищённой входящей ссылкой. */
int dvm_debug_census_node(DebugCensus *census, void *value);

/* [GC:] EN/RU: Add guarded strong root/edge; no retain/mark/destructor or arbitrary pointers.
 * Добавить guarded strong root/edge; без retain/mark/destructor либо arbitrary pointers. */
int dvm_debug_census_field(DebugCensus *census, void *cell, int root);


/* [GC:] EN/RU: Scan immutable GC map within rooted bounded data extent.
 * Читать immutable GC map внутри rooted bounded data extent. */
int dvm_debug_census_map(DebugCensus *census, Type *type, unsigned char *data, size_t extent, int root);


/* [GC:] EN/RU: Traverse unique managed graph with all incoming references guarded.
 * Обойти unique managed graph с guarded incoming references. */
void dvm_debug_census_graph(DebugCensus *census);


/* [GC:] EN/RU: Compute on demand from frozen published roots; return bounded native JSON.
 * Вычислить по запросу из frozen published roots; вернуть bounded native JSON. */
void dvm_debug_census(DebugTarget *target, char *output, size_t capacity);


/* [GC:] EN: Copy bounded fields reachable from one retained frame and its stop counter.
 * RU: Скопировать поля удержанного кадра и счётчик инструкций при остановке. */
struct DebugFrame;
void dvm_debug_watch(const struct DebugFrame *frame, unsigned int index, int pc, unsigned long steps, int writable,
                     char *output, size_t capacity);


/* [GC:] EN: Copy one declared array page from the exact retained frame.
 * RU: Скопировать страницу объявленного массива из точного удерживаемого кадра. */
void dvm_debug_watch_page(const struct DebugFrame *frame, int pc, unsigned long steps, const char *path,
                        size_t start, char *output, size_t capacity);


/* [GC:] EN: Resolve a declared scalar at pc and change it only if its current value matches oldhex.
 * RU: Найти объявленный скаляр по pc и заменить только при совпадении текущего значения с oldhex. */
void dvm_debug_watch_edit(const struct DebugFrame *frame, int pc, const char *path, const char *oldhex,
                          const char *newhex, char *output, size_t capacity);
#endif
