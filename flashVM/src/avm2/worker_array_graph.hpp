/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry class and Array bindings beside the in-process worker graph.
 * RU: Переносить связи Class и Array рядом с графом рабочего потока в одном процессе.
 */
#ifndef FVM_AVM2_WORKER_ARRAY_GRAPH_HPP
#define FVM_AVM2_WORKER_ARRAY_GRAPH_HPP
#include "worker_scope.hpp"
#include "../details/hash_table.hpp"
#include "../details/vector.hpp"
#include "flashvm/value.h"

struct FVM_AVM2Movie; /* Source or destination ABC domain. */

namespace fvm_avm2
{


/* EN: Identify two ordinary graph records and their shared ABC class index.
 * RU: Хранить индексы двух обычных записей графа и индекс их класса ABC. */
struct WorkerArrayBinding
{
    size_t array;  /* Native Array graph record. */
    size_t fields; /* Detached authored field table graph record. */
    size_t klass;  /* Class index in the worker's copy of the same ABC. */
};

typedef fvm_detail::map<size_t, WorkerScope> WorkerClassBindings; /* Class identities by graph record. */


/* [GC:] EN: Describe a rooted Array or class in the source domain. A probe omits bindings.
 * RU: Описать удерживаемый Array или класс исходного домена. Проверка не сохраняет связи. */
struct WorkerGraphCapture
{
    const FVM_AVM2Movie &movie; /* Borrowed verified source domain. */
    fvm_detail::vector<WorkerArrayBinding> *bindings; /* Owned by the caller, null for a probe. */
    WorkerClassBindings *classes; /* Class metadata owned by the caller, null for a probe. */


    /* [GC:] EN: Return the authored storage and class of this Array, including sealed subclasses.
     * RU: Вернуть авторское хранилище и класс Array, включая закрытые подклассы. */
    FVM_Result describe(FVM_Object &object, FVM_Object *&fields, size_t &klass) const;


    /* EN: Recognize an exact class token and optionally record its graph index.
     * RU: Распознать точный токен класса и при записи сохранить его индекс в графе. */
    bool capture_class(FVM_Object &object, size_t index) const;
};


/* [GC:] EN: Reconnect worker-local fields to already allocated class objects.
 * RU: Привязать поля потока к уже выделенным объектам классов. */
struct WorkerGraphRestore
{
    FVM_AVM2Movie &movie; /* Borrowed destination domain, with allocated class objects. */
    const fvm_detail::vector<WorkerArrayBinding> &bindings; /* Trusted out-of-band launch data. */
    const WorkerClassBindings &classes; /* Trusted class metadata outside the wire graph. */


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
