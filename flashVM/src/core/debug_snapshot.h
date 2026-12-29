/* Copyright (c) 2026 bhgv
 * EN: Native stop snapshots shared by local and remote AVM1 adapters.
 * RU: Нативные снимки остановок для локального и удалённого адаптеров AVM1.
 */
#ifndef FVM_DEBUG_SNAPSHOT_H
#define FVM_DEBUG_SNAPSHOT_H
#include "flashvm/debug.h"
#include "flashvm/gc_roots.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_DEBUG_FUNCTION_MAX 127U /* Maximum command function-name bytes. */
#define FVM_DEBUG_SOURCE_MAX 256U /* Maximum UTF-8 bytes in a source command or location. */
#define FVM_DEBUG_POINTS_MAX 896U /* Maximum bytes for source-point rows in .state. */
#define FVM_DEBUG_SNAPSHOT_MAX 3328U /* Leaves room for the base sample in the 4096-byte .state. */
#define FVM_DEBUG_FRAMES_MAX 4U /* Innermost frames included in .state. */
#define FVM_DEBUG_LOCALS_MAX 4U /* Copied raw locals per visible frame. */
#define FVM_DEBUG_WATCH_OBJECTS 256U /* Object identities across all pages of one stop. */
#define FVM_DEBUG_WATCH_PAGE_MAX 1024U /* Copied member rows per explicit request. */
#define FVM_DEBUG_WATCH_HEADER_MAX 96U /* Decimal fields and separators of a page reply. */
#define FVM_DEBUG_WATCH_CURSOR_MAX 65536UL /* Bound raw table traversal on a held owner. */

/* EN: Copy only bounded text and the stop identity across owners.
 * RU: Передавать между владельцами только ограниченный текст и номер остановки. */
typedef struct FVM_DebugSnapshot
{
    int stopped;         /* An activation remains held by its owning VM. */
    unsigned long stop;  /* Stop ID assigned by the caller before capture. */
    size_t length;       /* Valid byte count in snapshot. */
    char snapshot[FVM_DEBUG_SNAPSHOT_MAX]; /* Copied diagnostic rows. */
} FVM_DebugSnapshot;


/* [GC:] EN: Borrow reachable objects only on the stopped context's owner stack.
 * RU: Заимствовать достижимые объекты только в стеке остановленного владельца. */
typedef struct FVM_DebugWatchIndex
{
    FVM_Object *objects[FVM_DEBUG_WATCH_OBJECTS]; /* Identities are one-based in copied rows. */
    unsigned char entries[FVM_DEBUG_WATCH_OBJECTS]; /* True for a projected Dictionary pair. */
    FVM_GCRootScope *roots;                        /* Temporary roots held on the owner until resume. */
    unsigned int count;                            /* Populated prefix, including objects found in pages. */
} FVM_DebugWatchIndex;


/* EN: Exact request identifying one object's copied members at one stop.
 * RU: Точный запрос копии полей одного объекта на конкретной остановке. */
typedef struct FVM_DebugWatchQuery
{
    unsigned long task;   /* Zero identifies the timeline. */
    unsigned long stop;   /* Expected session-wide stop token. */
    unsigned long object; /* Stop-local object ID. */
    unsigned long cursor; /* Zero starts at the first own field. */
} FVM_DebugWatchQuery;


/* EN: A bounded response with no VM addresses or handles.
 * RU: Ограниченный ответ без адресов и дескрипторов VM. */
typedef struct FVM_DebugWatchPage
{
    char rows[FVM_DEBUG_WATCH_PAGE_MAX]; /* Semicolon-separated ordinary Watch edges. */
    size_t length;                    /* Copied bytes in rows. */
    unsigned long next;               /* Next cursor, or zero after the final available field. */
    int exact;                        /* Names in this page were copied exactly. */
} FVM_DebugWatchPage;


/* EN: One copied query and reply guarded by a debugger's existing latch.
 * RU: Запрос и ответ под существующим замком отладчика. */
typedef struct FVM_DebugWatchMailbox
{
    FVM_DebugWatchQuery query; /* Request to be taken by the VM owner. */
    FVM_DebugWatchPage page;   /* Owner-copied response. */
    int pending;               /* Set by requester, cleared by owner. */
    int accepted;              /* The responded request matched a readable object. */
} FVM_DebugWatchMailbox;


/* EN: Capture a bounded frame and Watch snapshot for point on context's thread.
 * The empty owner-local index stays alive through the same synchronous stop.
 * RU: Скопировать кадры и Watch для point в потоке владельца context. Пустой
 * index остаётся у владельца до завершения синхронной остановки. */
int fvm_debug_capture_snapshot(FVM_DebugSnapshot *, FVM_Context *, const FVM_DebugBreakpoint *,
    FVM_DebugWatchIndex *);


/* EN: Copy enabled source coordinates into bytes within capacity.
 * RU: Скопировать активные точки исходника в bytes в пределах capacity. */
size_t fvm_debug_snapshot_points(FVM_Context *, const char *abc_entry, char *bytes, size_t capacity);


/* EN: Classify a raw Watch object and assign its non-recycled owner-local serial.
 * RU: Определить вид объекта Watch и присвоить неповторяющийся номер владельца. */
char fvm_debug_watch_kind(FVM_Context *, FVM_Object *);
unsigned long fvm_debug_watch_identity(FVM_Context *, FVM_Object *);


/* [GC:] EN: Advance the private dictionary slot cursor. Return 1 for a borrowed
 * live entry, -1 for a retired weak key (cursor advances), or 0 at the end.
 * Set *next to null on each new page. The stopped owner borrows this iterator,
 * key and pair only during a single read-only page traversal.
 * RU: Продвинуть курсор словаря. 1 означает живую заимствованную запись,
 * -1 освобождённый слабый ключ с продвижением курсора, 0 конец.
 * Обнулить *next в начале страницы. Остановленный владелец заимствует итератор,
 * ключ и пару только на время чтения одной страницы без изменений. */
int fvm_debug_dictionary_next(FVM_Object *, unsigned long *, const void **, FVM_Value *, FVM_Value *);


/* [GC:] EN: Borrow the key and value of a pair already admitted by the same stop.
 * RU: Заимствовать ключ и значение пары, принятой на этой же остановке. */
int fvm_debug_dictionary_pair(FVM_Object *, FVM_Value *, FVM_Value *);


/* EN: Append raw frame roots and owned data edges while context is stopped.
 * RU: Дописать корни кадров и связи собственных данных на остановке context. */
void fvm_debug_capture_watch(FVM_DebugSnapshot *, FVM_Context *, size_t frames, FVM_DebugWatchIndex *);


/* [GC:] EN: Release identities after the synchronous stop on the same thread.
 * RU: Освободить номера после синхронной остановки в том же потоке. */
void fvm_debug_watch_release(FVM_DebugWatchIndex *);


/* EN: Decode four space-separated unsigned decimal fields in the counted request.
 * RU: Прочитать четыре беззнаковых десятичных поля с пробелами из запроса с длиной. */
int fvm_debug_watch_query(FVM_DebugWatchQuery *, const char *bytes, size_t size);


/* EN: Copy a page of own data at query's object/cursor on the paused owner.
 * RU: Скопировать страницу собственных полей для объекта и позиции query у владельца. */
int fvm_debug_watch_page(FVM_Context *, FVM_DebugWatchIndex *, const FVM_DebugWatchQuery *, FVM_DebugWatchPage *);


/* EN: Encode query and page in bytes. Return count, or zero if it does not fit.
 * RU: Закодировать запрос и страницу в bytes. Вернуть длину либо ноль при нехватке места. */
size_t fvm_debug_watch_page_text(const FVM_DebugWatchQuery *, const FVM_DebugWatchPage *, char *bytes, size_t capacity);


/* EN: Copy complete snapshot rows within capacity, returning the bytes copied.
 * RU: Скопировать целые строки в пределах capacity и вернуть число байтов. */
size_t fvm_debug_snapshot_text(const FVM_DebugSnapshot *, char *bytes, size_t capacity);


/* EN: Borrow the existing rooted display target during a stop in context.
 * RU: Заимствовать существующую цель с корнем на остановке в context. */
int fvm_debug_snapshot_target(FVM_Context *, FVM_Value *out);

/* [GC:] EN: Borrow the stopped frame's rooted receiver into out.
 * RU: Скопировать уже удерживаемый this остановленного кадра в out. */
int fvm_debug_snapshot_receiver(FVM_Context *, FVM_Value *out);

/* EN: Count the constant native Watch projections of a MovieClip owned by context.
 * RU: Получить число штатных полей Watch для MovieClip владельца context. */
size_t fvm_debug_snapshot_clip_field_count(FVM_Context *, FVM_Object *);

/* EN: Copy the given intrinsic scalar and borrow its immutable name. No guest code runs.
 * RU: Скопировать нативный скаляр и вернуть постоянное имя без исполнения кода гостя. */
int fvm_debug_snapshot_clip_field(FVM_Context *, FVM_Object *, size_t index, const char **name, FVM_Value *out);

/* [GC:] EN: Borrow the rooted explicit return operand during this stop.
 * RU: Заимствовать удерживаемый результат явного возврата во время остановки. */
int fvm_debug_snapshot_return(FVM_Context *, FVM_Value *);

#ifdef __cplusplus
}
#endif

#endif
