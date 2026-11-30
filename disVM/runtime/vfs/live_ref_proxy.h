/* Copyright (c) 2026 bhgv
 * EN: Receiver-local ADT shells bound to an exact caller's field endpoint.
 * RU: Локальные ADT получателя, привязанные к точному маршруту полей клиента.
 */
#ifndef DVM_LIVE_REF_PROXY_H
#define DVM_LIVE_REF_PROXY_H
#include "live_fields.h"

struct Array; /* Borrowed valid array during a snapshot. */
struct Heap; /* Managed header classified only at the GC boundary. */
typedef struct DVM_LiveRef DVM_LiveRef; /* Native binding pinned during one instruction. */


/* [GC:] EN: Decode a live key or obtain its original object at its issuer.
 * Return a managed owner, or NULL without publishing an invalid reference.
 * RU: Декодировать живой ключ либо вернуть исходный объект у владельца.
 * Результат удерживается вызывающим. При отказе вернуть NULL. */
void *dvm_live_ref_decode(DVM_CallChannels *channels, const char *shape, const FVM_SRecord *record);


/* EN: Test a valid retained Dis object for the native live-shell descriptor.
 * RU: Проверить удерживаемый объект Dis на дескриптор локальной оболочки. */
int dvm_live_ref_is_proxy(const void *object);


/* [GC:] EN: Encode a live object or grant. Return one for a record, zero for a
 * value-only route, or minus one on failure.
 * RU: Кодировать живой объект или выдачу. Вернуть 1 для записи, 0 для передачи
 * по значению либо -1 при ошибке. */
int dvm_live_ref_encode(DVM_CallChannels *channels, const char *shape, void *object,
    unsigned char index, void *bytes, size_t capacity, size_t *size);


/* [GC:] EN: Admit only the runtime's pointer-free live shells to Fast finalization.
 * Finalize a claimed last reference after the reader epoch. No guest I/O runs.
 * RU: Допустить в Fast только нативные оболочки без управляемых полей.
 * Освободить захваченную последнюю ссылку после эпохи читателей без I/O гостя. */
int dvm_live_ref_gc_eligible(const struct Heap *heap);
void dvm_live_ref_gc_finalize(struct Heap *heap);


/* EN: Check whether there is any live shell in this VM. No locks or allocation.
 * RU: Проверить наличие живой оболочки в VM без блокировки и выделения памяти. */
int dvm_live_ref_present(void);


/* EN: Retain a live binding for the exact receiver-local object, if present.
 * RU: Удержать точную привязку локального объекта получателя, если она есть. */
DVM_LiveRef *dvm_live_ref_acquire(const void *object);
void dvm_live_ref_release(DVM_LiveRef *reference);

/* [GC:] EN: Pin the indexing view containing an indirect element address.
 * RU: Удержать представление индексации по адресу его элемента. */
DVM_LiveRef *dvm_live_array_acquire(const void *address, uint32_t *index, uintptr_t *offset);

/* EN: Check for a retained remote array shell.
 * RU: Проверить, служит ли удерживаемый объект оболочкой удалённого массива. */
int dvm_live_array_is_view(const void *object);


/* [GC:] EN: Test whether an array or a slice uses a live remote backing.
 * RU: Проверить, опирается ли массив или срез на живой удалённый массив. */
int dvm_live_array_backed(const struct Array *);

/* [GC:] EN: Fetch an owned local array for an explicit copy or by-value encoding.
 * RU: Получить локальный массив для копирования или кодирования по значению. */
struct Array *dvm_live_array_snapshot(struct Array *);

/* [GC:] EN: Read a local owned span or replace it with the supplied concrete array.
 * RU: Получить локальную копию диапазона или заменить его переданным массивом. */
int dvm_live_array_range(struct Array *, size_t first, size_t count, struct Array **value, int write);

/* [GC:] EN: Assign a complete slice from a snapshot, preserving overlapping sources.
 * RU: Присвоить целый срез из снимка, сохранив семантику перекрывающихся границ. */
int dvm_live_array_assign(struct Array *destination, int64_t first, struct Array *source);

/* EN: Borrow the scalar layout while a native binding is retained.
 * RU: Получить заимствованную раскладку, пока удерживается привязка. */
const DVM_LiveFieldLayout *dvm_live_ref_layout(const DVM_LiveRef *reference);

/* EN: Borrow the source lease for cycle checks while the shell is rooted.
 * RU: Заимствовать исходную аренду для проверки циклов, пока оболочка под корнем. */
DVM_ReturnedLease *dvm_live_ref_lease(const void *object);


/* EN: Read or write one field using private typed storage. A borrowed expected value
 * requests an atomic comparison at the owner. Cancellation and uncertainty fail without replay.
 * RU: Прочитать или записать поле через типизированный буфер. Ожидаемое значение включает
 * атомарное сравнение у владельца. При отмене и неизвестном исходе повтора нет. */
DVM_LiveFieldResult dvm_live_ref_access(DVM_LiveRef *reference, unsigned slot, uint32_t index, int write,
    void *scalar, const void *expected);


/* [GC:] EN: Move a managed field between rooted staging and the exact owner.
 * RU: Перенести управляемое поле между временным корнем и точным владельцем. */
int dvm_live_ref_managed(DVM_LiveRef *reference, unsigned slot, uint32_t index, int write,
    struct DVM_StyxValueFrame *frame);

/* [GC:] EN: Capture one rooted indexing view of the exact array in this slot.
 * RU: Получить укоренённое представление точного массива для индексации поля. */
int dvm_live_ref_array(DVM_LiveRef *reference, unsigned slot, uint32_t index, struct DVM_StyxValueFrame *frame);
#endif
