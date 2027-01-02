/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native work items after ownership is handed off by a heap owner.
 * RU: Нативные задания после передачи владения от потока кучи.
 */
#ifndef FVM_GC_BACKGROUND_WORK_HPP
#define FVM_GC_BACKGROUND_WORK_HPP /* Private trace and retirement messages. */
#include "../common/string_ranges.hpp"
#include "../common/reference_pages.hpp"
#include "../../core/string_storage.hpp"
#include "flashvm/flashvm.h"

struct FVM_GCReplacement;
struct FVM_GCRetirement;


/* [GC:] EN: Private payload separated from an object before an owner callback.
 * RU: Частный ресурс, отсоединённый от объекта до колбэка владельца. */
struct FVM_GCResourceRelease
{
    void (*release)(void *); /* Audited destructor with no VM access. */
    void *payload;          /* Owned native data, independent of the object shell. */
};


/* [GC:] EN: An immutable edge source for one heap row or for the roots.
 * RU: Неизменяемый источник ссылок одной записи кучи или корней. */
struct FVM_GCPublishedRow
{
    size_t row;                 /* Heap position, or graph.count for roots. */
    FVM_GCReferencePages pages; /* Retained immutable references in this row. */
    bool strings_covered;      /* Worker resolved every string address against its prefix. */
};


/* [GC:] EN: Order reference versions by the corresponding heap row.
 * RU: Сравнить версии ссылок по номеру соответствующей записи кучи. */
inline bool fvm_gc_before_published_row(const FVM_GCPublishedRow &entry, size_t row)
{
    return entry.row < row;
}


/* [GC:] EN: Copied reachability graph using ordered heap identities and string
 * offsets. For an exact result, handles and buffer descriptors may be copied
 * into replacement tables. The tracer never dereferences those handles.
 * RU: Копия графа с идентификаторами объектов и смещениями строк. Для точного
 * результата указатели и описания буферов копируются в новые таблицы.
 * Поток обхода не читает объекты и буферы по этим указателям. */
struct FVM_GCGraph
{
    fvm_detail::vector<size_t> ends;         /* Exclusive edge ends per captured slot. */
    fvm_detail::vector<size_t> edges;        /* Contiguous adjacency lists. */
    fvm_detail::vector<FVM_GCPublishedRow> published; /* Reference versions retained in row order. */
    FVM_GCReferencePages pins;              /* Pin roots as of admission; later additions revoke certification. */
    fvm_detail::vector<size_t> roots;        /* Copied root indices. */
    fvm_detail::vector<size_t> candidates;   /* Unmarked slots in heap order for owner validation. */
    fvm_detail::vector<size_t> remark_slots; /* Only these original suspects may die in a callback follow-up. */
    fvm_detail::vector<size_t> identities;   /* Ordered slot identities when the sampled heap has gaps. */
    fvm_detail::vector<FVM_Object *> heap;    /* Opaque handles used for address lookup and exact publication. */
    fvm_detail::vector<unsigned char> callbacks; /* Per-row requirement for owner callbacks. */
    FVM_GCHeapPages object_pages;               /* Fixed heap identity prefix borrowed by the worker. */
    FVM_GCStringPages string_pages;             /* Fixed prefix borrowed by the tracing worker. */
    size_t string_origin;                       /* Numeric start of the sampled first string. */
    fvm_detail::vector<FVM_ContextString> strings; /* Copied descriptors, with no reads of the string buffers. */
    fvm_detail::vector<size_t> string_ends;  /* Exclusive ends of each row's string references. */
    fvm_detail::vector<size_t> string_edges; /* String views in rows, stored as relative addresses. */
    fvm_detail::vector<size_t> string_roots; /* String views in frame and context roots. */
    size_t stores;                          /* Owner-only: number of audited reference writes recorded. */
    FVM_GCRetirement *retirement;            /* Draft only until the owner accepts the exact result. */
    fvm_detail::vector<unsigned char> string_marks; /* Worker marks for reuse during ordinary validation. */
    FVM_StringGCRanges ranges;             /* [GC:] Numeric offsets sorted by the tracing worker. */
    size_t count;                           /* Stable prefix until cancellation or commit. */
    size_t last_identity;                   /* Last identity in the sampled allocation prefix. */
    size_t string_count;                    /* [GC:] Traced descriptor prefix at capture start. */
    unsigned long lost;                     /* Possible reference losses at capture start. */
    unsigned long debt;                     /* Allocation debt at capture start. */
    unsigned remark_depth;                  /* Prior callback passes in this collection. */
    FVM_GCGraph *next;                       /* Queue linkage, then detached snapshot chain. */
    void (*wake)(void *);                     /* Native-only callback, borrowed until cancel. */
    void *wake_state;                        /* Callback state valid under the worker mutex. */
    bool allow_replacement;                 /* Full trace may still require owner callbacks/bookkeeping. */
    bool full;                              /* Explicit owner requests complete rows and a receipt. */
    bool captured;                          /* Owner-only: all rows and roots have been copied. */
    bool urgent;                            /* Owner-only: pressure forced this collection during input. */
    bool exact;                             /* Certified edges and an eligible batch. */
    bool all_strings_live;                  /* Worker saw every sampled string through a live edge. */
    bool submitted;                         /* Owner-only: job is registered with the workers. */
    bool done;                              /* Result published under the worker mutex. */
    bool abandoned;                         /* Worker owns disposal if canceled before done. */
    FVM_Result result;                       /* Completion status committed with the candidates. */


    /* [GC:] EN: Start a draft for count objects through last_identity, strings
     * descriptors and sampled debt. Exact requests a replacement plan if eligible.
     * RU: Начать снимок count объектов до last_identity, strings строк и долга debt.
     * При exact подготовить план замены, если результат удовлетворяет условиям. */
    FVM_GCGraph(size_t count, size_t last_identity, size_t strings, unsigned long debt, bool exact)
        : string_origin(0), stores(0), retirement(0), count(count), last_identity(last_identity), string_count(strings), lost(0), debt(debt),
          remark_depth(0), next(0), wake(0), wake_state(0), allow_replacement(true), full(false), captured(false), urgent(false), exact(exact),
          all_strings_live(false), submitted(false),
          done(false), abandoned(false), result(FVM_OK)
    {
    }


    /* [GC:] EN: Discard any unpublished list of borrowed handles.
     * RU: Удалить неопубликованный список заимствованных указателей. */
    ~FVM_GCGraph();
};


/* [GC:] EN: Detached shells and string buffers. The owner unlinks all entries
 * and runs any owner-affine callbacks before passing the batch to retirement.
 * RU: Отсоединённые оболочки и буферы строк. До передачи пакета владелец
 * исключает записи и вызывает колбэки, которым нужен его поток. */
struct FVM_GCRetirement
{
    fvm_detail::vector<FVM_Object *> objects; /* Shells with only audited worker releases, if any. */
    fvm_detail::vector<char *> strings;       /* Buffers no longer in the context arena. */
    FVM_StringIndexEntry *string_nodes;       /* Extracted address entries and their arena buffers. */
    fvm_detail::vector<FVM_GCResourceRelease> releases; /* Audited payloads from mixed batches. */
    fvm_detail::vector<FVM_GCPublishedRow> published; /* Displaced reference versions released on retirement. */
    FVM_GCHeapPages object_pages;            /* Displaced heap descriptors released on retirement. */
    FVM_GCStringPages string_pages;          /* Displaced immutable string pages released on retirement. */
    FVM_GCReplacement *replacement;         /* Exact result, then displaced owner metadata. */
    FVM_GCGraph *snapshot;                   /* Chain of consumed traces released on the retirement lane. */
    FVM_GCRetirement *next;                  /* Queue linkage under the worker mutex. */
    bool *completion;                        /* Optional explicit caller receipt, under the same mutex. */


    /* [GC:] EN: Start an unlinked, empty retirement batch.
     * RU: Создать пустой пакет освобождения вне очереди. */
    FVM_GCRetirement() : string_nodes(0), replacement(0), snapshot(0), next(0), completion(0)
    {
    }


    /* [GC:] EN: Release descriptor storage. The reclaim lane separately frees
     * the objects and buffers of an accepted batch.
     * RU: Удалить таблицы. Объекты и буферы принятого пакета освобождает
     * поток освобождения. */
    ~FVM_GCRetirement();
};


/* [GC:] EN: Trace the submitted graph and publish the ordered candidate slots.
 * Published reference pages are read as addresses, without accessing VM objects.
 * Allocation failure sets graph.result.
 * RU: Обойти переданный граф и записать упорядоченные номера кандидатов. Доступа
 * к объектам VM нет. Ошибка выделения записывается в graph.result. */
void fvm_gc_trace_snapshot(FVM_GCGraph &graph);


/* [GC:] EN: Free all allocations in the detached batch, then delete it.
 * RU: Освободить память из отсоединённого пакета, затем удалить пакет. */
void fvm_gc_free_retirement(FVM_GCRetirement *batch);
#endif
