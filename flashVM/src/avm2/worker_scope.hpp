/* Copyright (c) 2026 bhgv
 * EN: Represent ActionScript worker scope identities without heap pointers.
 * RU: Представлять идентичности областей рабочего потока без указателей на кучу.
 */
#ifndef FVM_AVM2_WORKER_SCOPE_HPP
#define FVM_AVM2_WORKER_SCOPE_HPP
#include <stddef.h>

namespace fvm_avm2
{


/* EN: Select the heap-independent identity of a saved scope.
 * RU: Выбрать независимый от кучи идентификатор сохранённой области. */
enum WorkerScopeKind
{
    GlobalScope,   /* Ready script entry. */
    ClassScope,    /* Authored class in the same ABC domain. */
    BuiltinScope,  /* Native class identifier. */
    CapturedScope, /* Activation with serializable fields. */
    RepeatedScope, /* An earlier scope in this closure. */
    WithScope,     /* One serialized dynamic receiver. */
    ForeignClassScope /* Authored class in a copied peer plan. */
};


/* EN: One scope reference and the number of serialized activation fields it owns.
 * RU: Ссылка на область и число её сериализованных полей активации. */
struct WorkerScope
{
    WorkerScopeKind kind; /* Interpretation of index. */
    size_t index;         /* Script, class, native id, method or prior scope index. */
    size_t fields;        /* Nonzero for saved activation fields only. */
    size_t plan;          /* Launch ordinal for a copied class identity. */
};
}
#endif
