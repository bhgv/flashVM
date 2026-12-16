/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry authored instance and class bindings beside the in-process worker graph.
 * RU: Переносить связи авторских экземпляров и классов рядом с графом рабочего потока в одном процессе.
 */
#ifndef FVM_AVM2_WORKER_ARRAY_GRAPH_HPP
#define FVM_AVM2_WORKER_ARRAY_GRAPH_HPP
#include "worker_scope.hpp"
#include "worker_plan_lookup.hpp"
#include "instance_lineage.hpp"
#include "../details/hash_table.hpp"
#include "../details/vector.hpp"
#include "flashvm/value.h"

struct FVM_AVM2Movie; /* Source or destination ABC domain. */

namespace fvm_avm2
{


/* EN: Identify the receiver and its fields in the copied graph.
 * RU: Хранить индексы получателя и его полей в скопированном графе. */
struct WorkerInstanceBinding
{
    size_t instance; /* Receiver graph record. */
    size_t fields; /* Field table graph record, the receiver itself for an Object subclass. */
    size_t klass;    /* Class index in the defining ABC plan. */
    size_t plan;     /* Launch ordinal of the defining plan. */
};

typedef fvm_detail::map<size_t, WorkerScope> WorkerClassBindings; /* Class identities by graph record. */


/* EN: Connect one copied class method to its verified ABC method and copied receiver.
 * RU: Связать скопированный метод класса с проверенным методом ABC и получателем. */
struct WorkerMethodBinding
{
    size_t function; /* Graph record of the bound method. */
    size_t receiver; /* Graph record of its original receiver. */
    size_t method;   /* Verified method index within the declaring plan. */
    size_t plan;     /* Launch ordinal of the declaring plan. */
};

typedef fvm_detail::vector<WorkerMethodBinding> WorkerMethodBindings; /* Trusted bindings outside the graph bytes. */
typedef fvm_detail::map<size_t, const FVM_AVM2Movie *> WorkerDiscoveredPlans; /* Plans in a rooted input graph. */


/* [GC:] EN: Describe a rooted instance or class in the source domain. A probe omits bindings.
 * RU: Описать удерживаемый экземпляр или класс исходного домена. Проверка не сохраняет связи. */
struct WorkerGraphCapture
{
    const FVM_AVM2Movie &movie; /* Borrowed verified source domain. */
    fvm_detail::vector<WorkerInstanceBinding> *bindings; /* Owned by the caller, null for a probe. */
    WorkerClassBindings *classes; /* Class metadata owned by the caller, null for a probe. */
    WorkerMethodBindings *methods; /* Method metadata owned by the caller, null for a probe. */
    const WorkerPlanLookup *plans; /* Borrowed plan map, or null for a single plan. */
    WorkerDiscoveredPlans *discovered; /* Optional dry-run output, without writing bindings or leases. */


    /* EN: Encode an admitted plan or record it during discovery.
     * RU: Закодировать допущенный план либо учесть его при обходе графа. */
    size_t plan_index(const FVM_AVM2Movie *origin) const;


    /* [GC:] EN: Return borrowed fields, class and launch plan of an authored Object or Array.
     * Unsupported receivers fail without publishing a binding.
     * RU: Вернуть заимствованные поля, класс и план запуска для авторского Object или Array.
     * Неподдерживаемые получатели отклоняются без публикации связи. */
    FVM_Result describe(FVM_Object &object, FVM_Object *&fields, size_t &klass, size_t &plan) const;


    /* [GC:] EN: Reject a rooted Ref that needs its original class domain before exporting any graph leases.
     * RU: Отклонить удерживаемый Ref, которому нужен исходный домен класса, до выдачи аренд графа. */
    FVM_Result validate_ref(const FVM_Object &ref) const;


    /* EN: Recognize an exact class token and optionally record its graph index.
     * RU: Распознать точный токен класса и при записи сохранить его индекс в графе. */
    bool capture_class(FVM_Object &object, size_t index) const;


    /* [GC:] EN: Borrow the portable receiver of function, or return null.
     * On success return the verified method index and declaring plan ordinal.
     * RU: Заимствовать переносимого получателя function либо вернуть null.
     * При успехе вернуть проверенный индекс метода и номер объявившего плана. */
    FVM_Object *method_receiver(FVM_Object &function, size_t &method, size_t &plan) const;
};


/* [GC:] EN: Reconnect worker-local fields to already allocated class objects.
 * RU: Привязать поля потока к уже выделенным объектам классов. */
struct WorkerGraphRestore
{
    FVM_AVM2Movie &movie; /* Borrowed destination domain, with allocated class objects. */
    const fvm_detail::vector<WorkerInstanceBinding> &bindings; /* Trusted out-of-band launch data. */
    const WorkerClassBindings &classes; /* Trusted class metadata outside the wire graph. */
    const WorkerMethodBindings &methods; /* Trusted bound method metadata outside the wire graph. */
    const WorkerPlanLookup *plans; /* Borrowed plan map, or null for a single plan. */


    /* [GC:] EN: Prepare classes before the graph decoder starts its allocation transaction.
     * Lazy authored definitions can initialize only when restoring a result on its owner.
     * RU: Подготовить классы до транзакции выделения памяти при чтении графа.
     * Ленивые авторские определения запускаются только при получении результата владельцем. */
    FVM_Result prepare_classes(bool initialize_lazy) const;


    /* [GC:] EN: Read a prepared local class for index. NOT_FOUND selects ordinary graph restore.
     * RU: Прочитать готовый локальный класс для index. NOT_FOUND означает обычное восстановление. */
    FVM_Result read_class(size_t index, FVM_Object *&out) const;


    /* [GC:] EN: Restore references in unpublished objects, without calling constructors.
     * RU: Восстановить ссылки в неопубликованных объектах без вызова конструкторов. */
    FVM_Result apply(const fvm_detail::vector<FVM_Object *> &objects) const;
};
}
#endif
