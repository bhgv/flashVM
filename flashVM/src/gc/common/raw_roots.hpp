/* Copyright (c) 2027 bhgv
 * [GC:] EN: Account for explicit changes to legacy owner-only root vectors.
 * RU: Учитывать явные изменения прежних векторов корней владельца.
 */
#ifndef FVM_GC_RAW_ROOTS_HPP
#define FVM_GC_RAW_ROOTS_HPP /* Explicit raw root loss operations. */

#include "../../core/runtime.hpp"
#include "reference_pages.hpp"


/* [GC:] EN: Charge slots retaining objects or traced strings in the retired suffix of values, starting
 * at first. The context owner calls this only when roots are actually removed;
 * it neither reads the heap nor starts collection and cannot allocate.
 * RU: Учесть ячейки с объектами или собираемыми строками удаляемого суффикса values с first. Вызывает лишь
 * владелец при снятии корней; не читает кучу, не запускает сборку, не выделяет память. */
inline void fvm_gc_retire_raw_values(FVM_Context *context,
    const fvm_detail::vector<FVM_Value> &values, size_t first = 0)
{
    size_t lost = 0;
    for (size_t i = first; i < values.size(); ++i)
    {
        if (fvm_gc_object_slot(values[i]) ||
            (values[i].type == FVM_VALUE_STRING && fvm_gc_traces_text(context) &&
             fvm_gc_owned_text(context, values[i])))
        {
            ++lost;
        }
    }
    fvm_gc_add_loss(context->gc_background.loss_debt, lost);
}


/* [GC:] EN: Remove the top root from the owner's nonempty vector values; no GC
 * or callbacks run here. RU: Снять верхний корень непустого вектора values
 * владельца; сборщик и обратные вызовы здесь не запускаются. */
inline void fvm_gc_pop_raw_value(FVM_Context *context, fvm_detail::vector<FVM_Value> &values)
{
    fvm_gc_note_loss(context->gc_background.loss_debt, values.back(), 0, context);
    values.pop_back();
}


/* [GC:] EN: Resize owner roots to count, charging only removed cells. Shrinking
 * cannot allocate; growth uses the vector's normal allocation/error contract.
 * RU: Изменить длину корней владельца на count, учитывая лишь снятые ячейки.
 * Сокращение не выделяет память, рост использует обычный контракт вектора. */
inline void fvm_gc_resize_raw_values(FVM_Context *context,
    fvm_detail::vector<FVM_Value> &values, size_t count)
{
    if (count < values.size())
    {
        fvm_gc_retire_raw_values(context, values, count);
    }
    values.resize(count);
}


/* [GC:] EN: Replace slot with value, charging loss only if an object/metatable or traced text
 * reference is removed. Owner thread only; no allocation or guest execution.
 * RU: Заменить slot на value, учитывая лишь удаление ссылки на объект,
 * метатаблицу или собираемую строку. Только поток владельца; без выделений и исполнения гостя. */
inline void fvm_gc_store_raw_value(FVM_Context *context, FVM_Value &slot, const FVM_Value &value)
{
    fvm_gc_note_loss(context->gc_background.loss_debt, slot, &value, context);
    slot = value;
}
#endif
