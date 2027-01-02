/* Copyright (c) 2027 bhgv
 * EN: Check numeric field effects across re-entered AVM2 methods.
 * RU: Проверить изменения числовых полей при повторных входах в методы AVM2.
 */


/* EN: Select direct field accesses or an inlined method for the update.
 * RU: Выбрать прямой доступ к полям либо встроенный метод для обновления. */
enum SlicedFieldWrite
{
    SlicedOneField, /* Only this.value is accessed inside the method. */
    SlicedAliasedFields, /* Access this.value and the typed receiver's value. */
    SlicedLinearCall, /* Update this.value in a straight-line void method. */
    SlicedNullCall, /* Catch the failure of a call on a null typed argument. */
    SlicedBranchCall /* Update this.value by an amount chosen in the void method. */
};


/* EN: Write through the callee's receiver, with an optional choice of amount.
 * RU: Записать поле получателя, при необходимости выбрав величину изменения. */
Bytes sliced_field_callee(bool branching)
{
    const unsigned char scope[] = {0xd0, 0x30};
    Bytes code(scope, scope + sizeof(scope));
    if (branching)
    {
        const unsigned char compare[] = {0xd1, 0x24, 0};
        append(code, compare);
        const size_t high = branch(code, 0x17);
        const unsigned char one[] = {0x24, 1, 0xd5};
        append(code, one);
        const size_t join = branch(code, 0x10);
        link(code, high, code.size());
        const unsigned char two[] = {0x24, 2, 0xd5};
        append(code, two);
        link(code, join, code.size());
    }
    const unsigned char update[] = {0xd0, 0x2a, 0x66, 5, 0xd1, 0xa0, 0x61, 5, 0x47};
    append(code, update);
    return code;
}


/* EN: Count down by 2 + (remaining & 1), with a field update only on a
 * selected visit. Return the final field or the sum of both field views.
 * RU: Вычитать 2 + (remaining & 1), меняя поле только на выбранном проходе.
 * Вернуть итог поля либо сумму значений двух полей. */
Bytes sliced_field_body(SlicedFieldWrite shape)
{
    const unsigned char initial[] = {0xd0, 0x30, 0xd2, 0x63, 4};
    Bytes code(initial, initial + sizeof(initial));
    const size_t first_test = branch(code, 0x10);
    const size_t head = code.size();
    const unsigned char parity[] = {0x62, 4, 0xd3, 0xa8};
    append(code, parity);
    const size_t skip = branch(code, 0x12);
    if (shape == SlicedLinearCall)
    {
        const unsigned char call[] = {0xd0, 0x24, 1, 0x4f, 6, 1};
        append(code, call);
    }
    else if (shape == SlicedBranchCall)
    {
        const unsigned char call[] = {0xd0, 0x62, 4, 0x24, 4, 0xa8, 0x4f, 6, 1};
        append(code, call);
    }
    else
    {
        const unsigned char own[] = {0xd0, 0x2a, 0x66, 5, 0x24, 1, 0xa0, 0x61, 5};
        append(code, own);
    }
    if (shape != SlicedOneField)
    {
        const unsigned char other[] = {0xd1, 0xd0, 0x66, 5, 0x24, 2, 0xa0, 0x61, 5};
        append(code, other);
    }
    link(code, skip, code.size());
    const unsigned char advance[] = {0x62, 4, 0x62, 4, 0x24, 1, 0xa8, 0x24, 2, 0xc5, 0xc6, 0x63, 4};
    append(code, advance);
    link(code, first_test, code.size());
    const unsigned char test[] = {0x62, 4, 0x24, 0};
    append(code, test);
    link(code, branch(code, 0x17), head);
    const unsigned char result[] = {0xd0, 0x66, 5};
    append(code, result);
    if (shape != SlicedOneField)
    {
        const unsigned char add[] = {0xd1, 0x66, 5, 0xa0};
        append(code, add);
    }
    code.push_back(0x48);
    return code;
}


/* EN: Construct one or two typed receivers, publish a watched script slot,
 * invoke the method and read the actual fields again through ordinary ABC.
 * With indexed, pass [5] as the second argument of custom_run. A custom bump
 * can use a third local for its loop counter. An optional getter follows
 * the other names and uses the next method ordinal.
 * RU: Создать один или два типизированных экземпляра, опубликовать слот
 * наблюдения, вызвать метод и перечитать настоящие поля через обычный ABC.
 * При indexed передать [5] вторым аргументом custom_run. Свой bump может
 * использовать третий локальный слот для счётчика цикла. Необязательный
 * геттер получает следующий номер имени и метода. */
Bytes sliced_field_movie(SlicedFieldWrite shape, bool alias, unsigned int mask, double remaining,
                         const Bytes *custom_run = 0, bool indexed = false, const Bytes *custom_bump = 0,
                         size_t run_locals = 5, const Bytes *getter = 0, size_t run_stack = 3,
                         const Bytes *inner_getter = 0, size_t bump_stack = 3)
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 2};
    Bytes abc(pools, pools + sizeof(pools));
    number(abc, remaining);
    const char *names[] = {"Object", "SlicedCounter", "trace", "Number", "value", "bump", "run", "watched"};
    const unsigned char getters = inner_getter ? 2 : getter ? 1 : 0;
    u30(abc, sizeof(names) / sizeof(*names) + (indexed ? 2 : 1) + getters);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    if (indexed)
    {
        string(abc, "Array");
    }
    if (getter)
    {
        string(abc, "amount");
    }
    if (inner_getter)
    {
        string(abc, "innerAmount");
    }
    if (indexed)
    {
        const unsigned char indexed_spaces[] = {2, 0x16, 0, 2, 1, 1, static_cast<unsigned char>(11 + getters)};
        append(abc, indexed_spaces);
    }
    else
    {
        const unsigned char spaces[] = {2, 0x16, 0, 1, static_cast<unsigned char>(9 + getters)};
        append(abc, spaces);
    }
    for (unsigned char i = 1; i < 9; ++i)
    {
        const unsigned char name[] = {7, 1, i};
        append(abc, name);
    }
    if (indexed)
    {
        const unsigned char extra_names[] = {7, 1, 9, 0x1b, 1}; /* Array and public runtime key. */
        append(abc, extra_names);
    }
    const unsigned char getter_name = indexed ? 11 : 9;
    for (unsigned char i = 0; i < getters; ++i)
    {
        const unsigned char name[] = {7, 1, static_cast<unsigned char>((indexed ? 10 : 9) + i)};
        append(abc, name);
    }
    const unsigned char methods[] = {static_cast<unsigned char>(5 + getters), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        1, 0, 4, 0, 0, 3, 4, 2, static_cast<unsigned char>(indexed ? 9 : 4), 4, 0, 0};
    append(abc, methods);
    for (unsigned char i = 0; i < getters; ++i)
    {
        const unsigned char getter_method[] = {0, 4, 0, 0};
        append(abc, getter_method);
    }
    const unsigned char instance_traits[] = {
        0, 1, 2, 1, 1, 0, 2, static_cast<unsigned char>(3 + getters),
        5, 0, 1, 4, 0, 6, 1, 0, 3, 7, 1, 0, 4
    };
    append(abc, instance_traits);
    for (unsigned char i = 0; i < getters; ++i)
    {
        const unsigned char getter_trait[] = {static_cast<unsigned char>(getter_name + i), 2, 0, static_cast<unsigned char>(5 + i)};
        append(abc, getter_trait);
    }
    const unsigned char traits[] = {
        1, 0, 1, 0, 2, 2, 4, 1, 0, 8, 0, 2, 2, 0,
        static_cast<unsigned char>(5 + getters)
    };
    append(abc, traits);
    const unsigned char create[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2,
        0x60, 2, 0x42, 0, 0xd5};
    Bytes entry(create, create + sizeof(create));
    if (alias)
    {
        const unsigned char copy[] = {0xd1, 0xd6};
        append(entry, copy);
    }
    else
    {
        const unsigned char other[] = {0x60, 2, 0x42, 0, 0xd6, 0xd2, 0x24, 20, 0x61, 5};
        append(entry, other);
    }
    const unsigned char watched[] = {0xd0, 0xd1, 0x61, 8};
    append(entry, watched);
    if (shape == SlicedNullCall)
    {
        /* EN: Catch only the run call. Trace the field after the failed
         * nested dispatch. A normal return deliberately produces no trace.
         * RU: Перехватить исключение только из run. Вывести поле после
         * отказа вложенного вызова. Нормальный возврат оставляет trace пустым. */
        const unsigned char arguments[] = {0xd1, 0x20, 0x2f, 1, 0x24, static_cast<unsigned char>(mask)};
        append(entry, arguments);
        const unsigned char start = static_cast<unsigned char>(entry.size());
        const unsigned char invoke[] = {0x4f, 7, 3};
        append(entry, invoke);
        const unsigned char end = static_cast<unsigned char>(entry.size());
        entry.push_back(0x47);
        const unsigned char target = static_cast<unsigned char>(entry.size());
        const unsigned char caught[] = {0x29, 0xd0, 0x30, 0x5d, 3, 0xd1, 0x66, 5, 0x4f, 3, 1, 0x47};
        append(entry, caught);
        body(abc, 0, 4, 3, 0, 2, &entry[0], entry.size());
        const unsigned char handler[] = {start, end, target, 0, 0};
        abc[abc.size() - 2] = 1;
        abc.insert(abc.end() - 1, handler, handler + sizeof(handler));
    }
    else
    {
        const unsigned char arguments[] = {0x5d, 3, 0xd1, 0xd2};
        append(entry, arguments);
        if (indexed)
        {
            const unsigned char array[] = {0x24, 5, 0x56, 1}; /* items = [5] */
            append(entry, array);
        }
        else
        {
            const unsigned char count[] = {0x2f, 1};
            append(entry, count);
        }
        entry.push_back(mask <= 127 ? 0x24 : 0x25); /* pushbyte or pushshort */
        u30(entry, mask);
        const unsigned char invoke[] = {0x46, 7, 3, 0x4f, 3, 1,
            0x5d, 3, 0xd1, 0x66, 5, 0x4f, 3, 1, 0x5d, 3, 0xd2, 0x66, 5, 0x4f, 3, 1, 0x47};
        append(entry, invoke);
        body(abc, 0, 5, 3, 0, 2, &entry[0], entry.size());
    }

    const unsigned char empty[] = {0x47};
    const unsigned char ctor[] = {0xd0, 0x49, 0, 0xd0, 0x24, 10, 0x61, 5, 0x47};
    body(abc, 1, 0, 1, 2, 2, empty, sizeof(empty));
    body(abc, 2, 2, 1, 3, 3, ctor, sizeof(ctor));
    const Bytes bump = custom_bump ? *custom_bump : sliced_field_callee(shape == SlicedBranchCall);
    body(abc, 3, bump_stack, custom_bump ? 3 : 2, 3, 4, &bump[0], bump.size());
    const Bytes run = custom_run ? *custom_run : sliced_field_body(shape);
    body(abc, 4, indexed ? 4 : run_stack, std::max<size_t>(run_locals, indexed ? 6 : 5), 3, 4, &run[0], run.size());
    if (getter)
    {
        body(abc, 5, 3, 1, 3, 4, &(*getter)[0], getter->size());
    }
    if (inner_getter)
    {
        body(abc, 6, 3, 1, 3, 4, &(*inner_getter)[0], inner_getter->size());
    }
    return movie(abc, 0, false, 10);
}


#include "avm2_register_sliced_field_probe.inc"
