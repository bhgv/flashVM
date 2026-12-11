/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the sort plan, input roots and order private to one AVM2 invocation.
 * RU: Хранить план сортировки, корни и порядок внутри одного вызова AVM2.
 */
#ifndef FVM_AVM2_ARRAY_SORT_HPP
#define FVM_AVM2_ARRAY_SORT_HPP
#include "activation.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Order original indices while comparison code can reenter AVM2.
 * RU: Упорядочивать исходные индексы с возможностью вложенного исполнения AVM2. */
class ArrayOrder
{
    enum ItemKind
    {
        DefinedItem,   /* Entry eligible for the selected comparison. */
        UnorderedItem, /* Explicit undefined, or a non-object in a field sort. */
        MissingItem    /* Absent index. */
    };

    Activation &frame_;                        /* Calling activation, domain, and work budget. */
    const FVM_Value &receiver_;                /* Array or array-like object rooted by the caller. */
    const bool by_fields_;                     /* Use property keys rather than elements. */
    const size_t available_at_entry_;          /* Restore the caller's allocation allowance on exit. */
    FVM_Value callback_;                       /* Comparator already rooted in the calling arguments. */
    unsigned long flags_;                      /* Whole-sort options. */
    fvm_detail::vector<FVM_Value> names_;        /* [GC:] Counted public property names. */
    fvm_detail::vector<unsigned long> options_;  /* Flags for the corresponding property names. */
    fvm_detail::vector<FVM_Value> values_;       /* [GC:] Captured original elements. */
    fvm_detail::vector<FVM_Value> keys_;         /* [GC:] Single sortOn key read once per element. */
    fvm_detail::vector<FVM_Value> pair_;         /* [GC:] Live coercion operands and callback result. */
    fvm_detail::vector<ItemKind> kinds_;         /* Classify explicit undefined and absent entries. */
    fvm_detail::vector<size_t> order_;           /* Original index at each output position. */


    /* [GC:] EN: Read the sort arguments, using count entries rooted by the caller.
     * RU: Прочитать count аргументов сортировки, удерживаемых вызывающим кодом. */
    FVM_Result read_options(size_t count, const FVM_Value *args);


    /* [GC:] EN: Read rooted field names and scalar or per-field flags using AS3 conversions.
     * RU: Прочитать удерживаемые имена полей и общие либо отдельные флаги с приведением AS3. */
    FVM_Result read_fields(const FVM_Value &names, const FVM_Value &options);


    /* EN: Convert rooted value to a 32-bit option mask. Return failure if coercion throws.
     * RU: Преобразовать удерживаемое value в 32-битную маску, передать исключение при ошибке. */
    FVM_Result option_mask(FVM_Value value, unsigned long &out);


    /* [GC:] EN: Capture length indexed values and distinguish own or inherited holes.
     * RU: Снять length индексированных значений и различить пропуски в цепочке прототипов. */
    FVM_Result capture(unsigned long length);


    /* [GC:] EN: Read counted field key on item. Missing fields are returned as undefined.
     * RU: Прочитать поле key с известной длиной у item. Для пропуска вернуть undefined. */
    FVM_Result read_field(const FVM_Value &item, const FVM_Value &key, FVM_Value &out);


    /* EN: Compare entries at original indices left and right. Set sign on success.
     * RU: Сравнить записи по исходным индексам left и right. При успехе записать знак. */
    FVM_Result compare(size_t left, size_t right, int &sign);


    /* [GC:] EN: Compare initial pair_ values using options and write the sign.
     * RU: Сравнить исходные значения pair_ с параметрами options и записать знак. */
    FVM_Result compare_pair(unsigned long options, int &sign);


    /* [GC:] EN: Read public field index on left and right, then compare.
     * RU: Прочитать публичное поле index у left и right и сравнить значения. */
    FVM_Result compare_field(const FVM_Value &left, const FVM_Value &right, size_t index, int &sign);


    /* EN: Merge index runs into a stable order, polling the shared budget.
     * RU: Слить серии индексов с устойчивым порядком и проверкой общего бюджета. */
    FVM_Result merge();


    /* EN: Compare adjacent entries. Set duplicate when any sort keys compare equal.
     * RU: Сравнить соседние записи. Установить duplicate при равенстве ключей. */
    FVM_Result check_unique(bool &duplicate);


    /* [GC:] EN: Return indices or write sorted values to the receiver and return it.
     * RU: Вернуть индексы либо записать отсортированные значения в получатель и вернуть его. */
    FVM_Result publish(FVM_Value &out);

  public:


    /* [GC:] EN: Start a sort on a rooted receiver in frame, with optional field comparisons.
     * RU: Начать сортировку удерживаемого receiver в frame с возможным сравнением полей. */
    ArrayOrder(Activation &frame, const FVM_Value &receiver, bool fields);


    /* EN: Return the workspace allowance after success, failure, or unwinding.
     * RU: Вернуть резерв рабочего пространства при успехе, ошибке или раскрутке стека. */
    ~ArrayOrder();


    /* [GC:] EN: Sort using rooted args and produce a result in out. Propagate comparison failures.
     * RU: Отсортировать с удерживаемыми args, записать результат в out либо передать ошибку сравнения. */
    FVM_Result run(size_t count, const FVM_Value *args, FVM_Value &out);
};
}

#endif
