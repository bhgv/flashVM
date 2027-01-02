/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep persistent versions of managed references at their write sites.
 * RU: Хранить версии управляемых ссылок в местах записи.
 */
#ifndef FVM_GC_REFERENCE_PAGES_HPP
#define FVM_GC_REFERENCE_PAGES_HPP /* Private sparse reference storage. */

#include "flashvm/value.h"
#include <climits>

struct FVM_GCReferencePage;
struct FVM_GCVisitor;


/* [GC:] EN: Only these parts of a value can keep an allocation live.
 * A worker treats the pointers as addresses and never dereferences them.
 * RU: Только эти части значения могут удерживать выделения. Рабочий поток
 * использует указатели как адреса и не обращается по ним к памяти. */
struct FVM_GCReferences
{
    FVM_Object *object;   /* Object value, or null for a primitive. */
    FVM_Object *metadata; /* Metatable of either an object or a primitive. */
    const char *text;     /* Possibly interior string view, or null. */


    /* [GC:] EN: Test whether this value contributes an edge. / RU: Проверить наличие ссылки. */
    bool empty() const
    {
        return !object && !metadata && !text;
    }


    /* [GC:] EN: Compare addresses without accessing the allocations.
     * RU: Сравнить адреса без обращения к выделенной памяти. */
    bool operator==(const FVM_GCReferences &other) const
    {
        return object == other.object && metadata == other.metadata && text == other.text;
    }
};


/* [GC:] EN: Identify a value with a managed component before building a projection.
 * RU: Определить наличие управляемых ссылок перед построением отражения. */
inline bool fvm_gc_has_reference(const FVM_Value &value)
{
    return value.metatable || value.type == FVM_VALUE_OBJECT || value.type == FVM_VALUE_STRING;
}


/* [GC:] EN: Project value to the three managed references.
 * RU: Получить три управляемые ссылки из value. */
inline FVM_GCReferences fvm_gc_references(const FVM_Value &value)
{
    const FVM_GCReferences refs = {value.type == FVM_VALUE_OBJECT ? value.object : 0,
        value.metatable, value.type == FVM_VALUE_STRING ? value.string : 0};
    return refs;
}


/* [GC:] EN: Count object-bearing slots, excluding scalar text and null references.
 * RU: Считать ячейки с объектами, исключая текст и нулевые ссылки. */
inline bool fvm_gc_object_slot(const FVM_Value &value)
{
    return (value.type == FVM_VALUE_OBJECT && value.object) || value.metatable;
}


/* [GC:] EN: Saturating addition for owner-local possible loss debt.
 * RU: Насыщаемое прибавление к счётчику возможных потерь владельца. */
inline void fvm_gc_add_loss(unsigned long &debt, size_t count)
{
    debt = count > ULONG_MAX - debt ? ULONG_MAX : debt + static_cast<unsigned long>(count);
}


/* [GC:] EN: Report the context-owned buffer behind a string, including a
 * counted interior view. No allocation, no heap scan, only owner index reads.
 * RU: Найти буфер строки context, включая срез. Без выделения и обхода
 * кучи; читается лишь индекс владельца. */
const char *fvm_gc_owned_text(FVM_Context *context, const FVM_Value &value);


/* [GC:] EN: Report whether context currently collects strings.
 * RU: Проверить текущий режим сборки строк context. */
bool fvm_gc_traces_text(const FVM_Context *context);


/* [GC:] EN: Test whether before loses an object/metatable edge in after.
 * RU: Проверить потерю объектной ссылки или метатаблицы before при after. */
inline bool fvm_gc_object_lost(const FVM_Value &before, const FVM_Value *after)
{
    return (before.type == FVM_VALUE_OBJECT && before.object &&
            (!after || after->type != FVM_VALUE_OBJECT || after->object != before.object)) ||
        (before.metatable && (!after || after->metatable != before.metatable));
}


/* [GC:] EN: Test whether a traced text edge was removed. Views of the same
 * owned allocation keep it alive; borrowed external text cannot lose it.
 * RU: Проверить снятие ссылки на собираемый буфер. Срезы одного выделения
 * удерживают его; внешняя строка не теряет буфер арены. */
inline bool fvm_gc_text_lost(FVM_Context *context, const FVM_Value &before, const FVM_Value *after)
{
    if (before.type != FVM_VALUE_STRING || !before.string ||
        (after && after->type == FVM_VALUE_STRING && before.string == after->string) ||
        !fvm_gc_traces_text(context))
    {
        return false;
    }
    const char *owner = fvm_gc_owned_text(context, before);
    return owner && (!after || fvm_gc_owned_text(context, *after) != owner);
}


/* [GC:] EN: Charge at most one possible loss for a removed slot, including a
 * traced owned text buffer. Never collect or allocate on the write path.
 * RU: Учесть не более одной возможной потери на снятую ячейку, включая
 * собираемый буфер строки. Не запускать сборку или выделение на записи. */
inline void fvm_gc_note_loss(unsigned long &debt, const FVM_Value &before, const FVM_Value *after,
    FVM_Context *context = 0)
{
    if (debt != ULONG_MAX && (fvm_gc_object_lost(before, after) ||
        fvm_gc_text_lost(context, before, after)))
    {
        ++debt;
    }
}


/* [GC:] EN: A sparse index of reference pages with one writer. Copies retain
 * a snapshot in constant time. A writer clones only shared pages it changes.
 * RU: Разреженный индекс страниц ссылок с одним писателем. Копия удерживает
 * снимок за постоянное время. Писатель копирует только изменяемые общие страницы. */
class FVM_GCReferencePages
{
    FVM_GCReferencePage *root_; /* Retained tree root, or null for a small view. */
    FVM_GCReferences one_;     /* First reference triple, held inline until a second is installed. */
    size_t index_;             /* Index of the inline triple when populated. */
    unsigned int shift_;       /* Radix shift at the root above its leaf cells. */
    bool valid_;               /* False after allocation failure or without atomics. */

public:

    /* [GC:] EN: Begin with an empty index. / RU: Создать пустой индекс. */
    FVM_GCReferencePages();

    /* [GC:] EN: Retain a fixed view of source. / RU: Удержать неизменяемый вид source. */
    FVM_GCReferencePages(const FVM_GCReferencePages &source);

    /* [GC:] EN: Release the reference tree. / RU: Отпустить дерево ссылок. */
    ~FVM_GCReferencePages();

    /* [GC:] EN: Retain source before releasing the previous view.
     * RU: Удержать source до освобождения прежнего вида. */
    FVM_GCReferencePages &operator=(const FVM_GCReferencePages &source);

    /* [GC:] EN: Update the shadow of slot. On allocation failure, invalidate
     * only the shadow, leaving the authoritative store in place.
     * RU: Обновить отражение slot. При отказе памяти отключить только отражение,
     * сохранив исходное хранилище. */
    void store(size_t slot, const FVM_GCReferences &refs);

    /* [GC:] EN: Restore an empty, valid index when supported. / RU: Восстановить пустой индекс. */
    void clear();

    /* [GC:] EN: Check whether this version describes all of its slots.
     * RU: Проверить полноту записей этой версии. */
    bool valid() const { return valid_; }

    /* [GC:] EN: Check for inline roots or retained pages, which may contain
     * empty leaves after writes. / Проверить наличие встроенных ссылок или страниц. */
    bool has_references() const { return root_ || !one_.empty(); }

    /* [GC:] EN: Compare a live version with other while the job retains it.
     * RU: Сравнить текущую версию с other, пока задание удерживает её. */
    bool same_version(const FVM_GCReferencePages &other) const;

    /* [GC:] EN: Visit one retained reference version. On a worker, use a
     * visitor whose callbacks only consume opaque addresses.
     * RU: Обойти удерживаемую версию. В потоке GC обработчики используют
     * только непрозрачные адреса. */
    void visit(const FVM_GCVisitor &visitor) const;
};


/* [GC:] EN: Update the authoritative value at index and its reference
 * version. Numeric writes in scalar loops avoid touching the tree.
 * RU: Обновить ячейку index и отражение ссылок. Числовые записи не трогают дерево. */
inline void fvm_gc_store_ref(FVM_GCReferencePages &pages, size_t index, FVM_Value &slot, const FVM_Value &value)
{
    if (fvm_gc_has_reference(slot) || fvm_gc_has_reference(value))
    {
        const FVM_GCReferences before = fvm_gc_references(slot);
        const FVM_GCReferences after = fvm_gc_references(value);
        if (!(before == after))
        {
            pages.store(index, after);
        }
    }
    slot = value;
}
#endif
