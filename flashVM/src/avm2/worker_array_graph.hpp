/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry authored Array bindings beside the ordinary in-process worker graph.
 * RU: Переносить связи авторских Array рядом с обычным графом потока в одном процессе.
 */
#ifndef FVM_AVM2_WORKER_ARRAY_GRAPH_HPP
#define FVM_AVM2_WORKER_ARRAY_GRAPH_HPP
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


/* [GC:] EN: Describe a rooted Array in the source domain. A probe omits bindings.
 * RU: Описать удерживаемый Array в домене источника. Проверка не сохраняет связи. */
struct WorkerArrayCapture
{
    const FVM_AVM2Movie &movie; /* Borrowed verified source domain. */
    fvm_detail::vector<WorkerArrayBinding> *bindings; /* Owned by the caller, null for a probe. */


    /* [GC:] EN: Return the authored storage and class of this Array, including sealed subclasses.
     * RU: Вернуть авторское хранилище и класс Array, включая закрытые подклассы. */
    FVM_Result describe(FVM_Object &object, FVM_Object *&fields, size_t &klass) const;
};


/* [GC:] EN: Reconnect worker-local fields to already allocated class objects.
 * RU: Привязать поля потока к уже выделенным объектам классов. */
struct WorkerArrayRestore
{
    FVM_AVM2Movie &movie; /* Borrowed destination domain, with allocated class objects. */
    const fvm_detail::vector<WorkerArrayBinding> &bindings; /* Trusted out-of-band launch data. */


    /* [GC:] EN: Resolve lazy classes in the launch domain before decoding a worker result.
     * Run script initialization with its normal budget. No Array constructor is called.
     * RU: Разрешить ленивые классы домена запуска перед чтением результата потока.
     * Использовать обычный бюджет инициализатора скрипта. Конструкторы Array не вызываются. */
    FVM_Result prepare_result_classes() const;


    /* [GC:] EN: Restore references in unpublished objects, without calling constructors.
     * RU: Восстановить ссылки в неопубликованных объектах без вызова конструкторов. */
    FVM_Result apply(const fvm_detail::vector<FVM_Object *> &objects) const;
};
}
#endif
