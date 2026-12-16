/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry authored class slot constraints and copied values between local VM heaps.
 * RU: Переносить ограничения классовых слотов и копии значений между локальными кучами VM.
 */
#ifndef FVM_LOCAL_CLASS_CELL_HPP
#define FVM_LOCAL_CLASS_CELL_HPP
#include "variable_refs.hpp"
#include "../avm2/worker_array_graph.hpp"
#include <stdint.h>

struct FVM_LocalCell;


/* EN: Identify one slot declaration independently of its managed plan address.
 * RU: Определять объявление слота независимо от адреса управляемого плана. */
struct FVM_ClassCellType
{
    uint64_t plan;         /* Exact process-local identity, zero for an ordinary cell. */
    FVM_RefCheck check;    /* Coercion against a local copy of that declaration. */
    unsigned long ordinal; /* Field or activation slot selected by check. */
};

typedef fvm_detail::map<uint64_t, bool> FVM_ClassCellPlanSet; /* Exact declarations retained by a local holder. */


/* EN: Own the data and trusted class bindings of one immutable replacement.
 * RU: Владеть данными и проверенными привязками классов одной неизменяемой замены. */
struct FVM_ClassCellSnapshot
{
    unsigned long leases;       /* Store and readers, protected by the owning cell lock. */
    unsigned char *data;        /* Owned graph bytes. */
    size_t size;                /* Length of data. */
    uint64_t marker;            /* Nonzero identity of this value on its optional wire. */
    fvm_detail::vector<uint64_t> plans; /* Exact plan identities in graph ordinal order. */
    fvm_detail::vector<fvm_avm2::WorkerInstanceBinding> instances; /* Preserved authored instance bindings. */
    fvm_avm2::WorkerClassBindings classes; /* Preserved class value bindings. */
    fvm_avm2::WorkerMethodBindings methods; /* Preserved bound methods on copied receivers. */


    /* EN: Make an empty snapshot with one owner. / RU: Создать пустой снимок с одним владельцем. */
    FVM_ClassCellSnapshot() : leases(1), data(0), size(0), marker(0) {}


    /* EN: Release the snapshot's graph bytes. / RU: Освободить байты графа снимка. */
    ~FVM_ClassCellSnapshot();
};


/* [GC:] EN: Copy constraint's declaration identity into type. Null selects an ordinary cell.
 * RU: Скопировать идентичность объявления constraint в type. Null выбирает обычную ячейку. */
FVM_Result fvm_class_cell_type(const FVM_RefConstraint *constraint, FVM_ClassCellType &type);


/* [GC:] EN: Borrow the matching declaration in context into out, or return NOT_FOUND for an ordinary cell.
 * RU: Заимствовать в out точное объявление в context. Для обычной ячейки вернуть NOT_FOUND. */
FVM_Result fvm_class_cell_constraint(FVM_Context *context, const FVM_ClassCellType &type, FVM_RefConstraint &out);


/* [GC:] EN: Root the unambiguous receiving plans in holder and list their identities in accepted.
 * RU: Удержать однозначные планы получателя в holder и записать их идентификаторы в accepted. */
FVM_Result fvm_class_cell_enroll(FVM_Context *context, FVM_Object &holder, FVM_ClassCellPlanSet &accepted);


/* [GC:] EN: Check value in the local declaration and copy a capability-free snapshot into out.
 * The caller owns the returned snapshot. Null is represented by a null pointer.
 * Failure leaves out untouched.
 * RU: Проверить value по локальному объявлению и создать в out снимок без живых ресурсов.
 * Снимком владеет вызывающий код. Значению null соответствует нулевой указатель.
 * При ошибке out сохраняется. */
FVM_Result fvm_class_cell_encode(FVM_Context *context, const FVM_ClassCellType &type,
                                 const FVM_Value &value, FVM_ClassCellSnapshot *&out);


/* [GC:] EN: Restore snapshot in context from its exact local plans. The caller retains the snapshot.
 * RU: Восстановить snapshot в context по точным локальным планам. Снимок удерживает вызывающий код. */
FVM_Result fvm_class_cell_decode(FVM_Context *context, const FVM_ClassCellSnapshot &snapshot,
                                 const FVM_Object &holder, FVM_Value *out);


/* EN: Consume the creator's current proposal under its operation lock. The
 * caller owns frame after success. An empty queue has revision zero.
 * RU: Принять предложение через fid создателя под замком операций.
 * При успехе кадром владеет вызывающий. Пустая очередь даёт ревизию ноль. */
FVM_Result fvm_class_cell_recv_offer(FVM_LocalCell &cell, uint64_t &revision,
                                    unsigned char *&frame, size_t &size);


/* [GC:] EN: Encode a locally constructed value with the bound class constraint
 * and apply it only if revision is still current. Conflict sets applied false.
 * RU: Снять граф локально созданного значения с проверкой исходного класса
 * и применить при совпадении revision. Конфликт даёт applied false. */
FVM_Result fvm_class_cell_commit_offer(FVM_Context *context, FVM_LocalCell &cell,
                                      uint64_t revision, const FVM_Value &value, bool &applied);


/* EN: Copy plan identities of the registry's retained alternatives under the operation lock.
 * RU: Скопировать идентификаторы планов доступных реестру снимков под замком операций. */
FVM_Result fvm_class_cell_published_ids(FVM_LocalCell &cell, FVM_ClassCellPlanSet &ids);


/* [GC:] EN: Discover the local plans corresponding to the cell's approved frame history.
 * RU: Найти локальные планы, соответствующие сохранённым подтверждённым кадрам ячейки. */
FVM_Result fvm_class_cell_discover(FVM_LocalCell &cell, const fvm_avm2::WorkerGraphCapture &graph);


/* EN: Report that a receiver lacks an exact plan needed by the cell's value.
 * RU: Сообщить, что у получателя нет точного плана, необходимого значению ячейки. */
FVM_Result fvm_class_cell_missing_plan(FVM_Context *context);
#endif
