/* Copyright (c) 2026 bhgv
 * EN: Private graph capture policy for projecting selected live accessors to data.
 * RU: Внутренняя политика записи выбранных живых аксессоров в граф как данных.
 */
#ifndef FVM_GRAPH_SLOT_READER_HPP
#define FVM_GRAPH_SLOT_READER_HPP
#include "flashvm/value.h"

struct FVM_AccessorEntry;
namespace fvm_avm2
{
struct WorkerArrayCapture;
struct WorkerArrayRestore;
}


/* [GC:] EN: Borrow the accessor and owner for one read. FVM_NOT_FOUND keeps the
 * existing graph encoding. Return other failures to abort. A reader must retain
 * values it returns, and must not run script or mutate the source graph.
 * RU: Заимствовать аксессор и владельца на одно чтение. FVM_NOT_FOUND оставляет
 * существующее кодирование, другие ошибки прекращают запись. Читатель удерживает
 * результаты и не выполняет сценарий или изменение исходного графа. */
typedef FVM_Result (*FVM_GraphSlotRead)(FVM_Context *, FVM_Object *,
    const FVM_AccessorEntry &, void *, FVM_Value *);


/* [GC:] EN: Optionally substitute a copied value for a borrowed data entry.
 * Same ownership and status policy as FVM_GraphSlotRead.
 * RU: При необходимости заменить заимствованные данные копией. Правила
 * владения и результатов такие же, как у FVM_GraphSlotRead. */
typedef FVM_Result (*FVM_GraphValueRead)(FVM_Context *, const FVM_Value &, void *, FVM_Value *);


struct FVM_GraphSlotReader
{
    FVM_GraphSlotRead read; /* Optional projection called under the native GC barrier. */
    FVM_GraphValueRead value; /* Optional substitution before recording graph identities. */
    void *state;           /* Borrowed reader state valid until serialization finishes. */
    bool detached_code;    /* Permit compiler-marked stateless functions without a timeline. */
    bool data_only;        /* Disallow retained or exported capabilities. */
    const fvm_avm2::WorkerArrayCapture *arrays; /* Optional private in-process Array bindings. */
};


/* [ASINC] [GC:] EN: Serialize value with an optional reader for known live slots.
 * Caller owns data on success and releases it with fvm_serialized_free. On failure
 * output is empty. Use on the owning context thread. The reader may block on I/O.
 * RU: Сериализовать value с необязательным читателем известных живых слотов.
 * При успехе data освобождается через fvm_serialized_free, при ошибке выход пуст.
 * Вызов идёт в потоке контекста. Читатель может ждать ввода-вывода. */
FVM_Result fvm_serialize_graph_slots(FVM_Context *context, const FVM_Value *value,
    unsigned char **data, size_t *size, const FVM_GraphSlotReader *reader);


/* [GC:] EN: Decode the graph atomically and reconnect optional private worker Array bindings.
 * RU: Атомарно прочитать граф и восстановить необязательные закрытые связи Array потока. */
FVM_Result fvm_deserialize_graph_slots(FVM_Context *context, const void *data, size_t size,
    FVM_Value *out, const fvm_avm2::WorkerArrayRestore *arrays);
#endif
