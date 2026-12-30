/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared description of live roots and managed object edges.
 * RU: Общий обход живых корней и ссылок объектов.
 */
#ifndef FVM_GC_EDGES_HPP
#define FVM_GC_EDGES_HPP /* Private collector traversal declarations. */
#include "flashvm/value.h"

class FVM_GCReferencePages; /* Version held by a detached tracing job. */


/* [GC:] EN: Borrow one owner-local consumer and its state for a traversal.
 * RU: Заимствовать обработчики и их состояние на время обхода владельцем. */
struct FVM_GCVisitor
{
    void *state;                               /* Borrowed by both callbacks. */
    void (*object)(void *, FVM_Object *);       /* Record a non-null object edge. */
    void (*string)(void *, const char *);       /* Record a string view, or null to skip strings. */
    bool (*version)(void *, const FVM_GCReferencePages &); /* Retain or certify a reference version. */


    /* [GC:] EN: Emit the references in a borrowed value, including its metatable.
     * RU: Передать ссылки из заимствованного значения, включая метатаблицу. */
    void value(const FVM_Value &value) const;


    /* [GC:] EN: Publish valid pages if the consumer accepts them. Report
     * whether the caller can skip traversal of the authoritative values.
     * RU: Передать действующие страницы поддерживающему их обработчику.
     * Вернуть, можно ли пропустить обход исходных значений. */
    bool publish(const FVM_GCReferencePages &pages) const;
};


/* [GC:] EN: Visit the active stack, register and context roots with visitor.
 * The owner also supplies pins from its heap table.
 * RU: Передать visitor корни стека, регистров и контекста. Явные удержания
 * владелец добавляет при обходе таблицы кучи. */
void fvm_gc_visit_roots(const FVM_Context *context, const FVM_GCVisitor &visitor);


/* [GC:] EN: Count variable-sized entries visited in one object row.
 * RU: Посчитать переменное число записей при обходе строки объекта. */
size_t fvm_gc_edge_entries(const FVM_Object *object, bool versions);


/* [GC:] EN: Visit the strong edges of object on its owner thread.
 * RU: Передать visitor сильные ссылки object в потоке владельца. */
void fvm_gc_visit_edges(const FVM_Object *object, const FVM_GCVisitor &visitor);
#endif
