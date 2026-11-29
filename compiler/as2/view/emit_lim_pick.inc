/* Copyright (c) 2026 bhgv
 * EN: Lower qualified pick constructors using the common named-record emitter.
 * RU: Понижать квалифицированные конструкторы pick общим эмиттером именованных записей.
 */


/* EN: Mark the common record as a tagged base before reading its variants.
 * RU: Пометить общую запись как базу с тегами перед разбором вариантов. */
void emit_adt_pick(void)
{
    if (failed || !limbo_adt)
    {
        return;
    }
    for (unsigned i = 0; i < limbo_adt->count; ++i)
    {
        if (!strcmp(limbo_adt->fields[i], "tag"))
        {
            failed = 1;
            return;
        }
    }
    limbo_pick = limbo_adt;
    limbo_pick->tagged = 1;
    ++limbo_adts_count;
}


/* EN: Stage one case with the base fields and its consumed exact tag.
 * RU: Подготовить вариант с полями базы и прочитанным точным тегом. */
void emit_adt_case_begin(void)
{
    if (failed || !limbo_pick || limbo_adts_count == AS2_LIMBO_ADTS)
    {
        failed = 1;
        return;
    }
    limbo_adt = limbo_adts + limbo_adts_count;
    *limbo_adt = *limbo_pick;
    limbo_adt->tagged = 0;
    limbo_adt->base = limbo_pick;
    if (!name(limbo_adt->tag) || !qualified(limbo_adt->name, sizeof(limbo_adt->name),
        limbo_pick->name, limbo_adt->tag) || adt_named(limbo_adt->name))
    {
        failed = 1;
    }
}


/* EN: Commit a case with an actual fixed field layout.
 * RU: Подтвердить вариант с фиксированной раскладкой полей. */
void emit_adt_case_end(void)
{
    if (failed || !limbo_adt || !limbo_adt->count)
    {
        failed = 1;
        return;
    }
    ++limbo_adts_count;
    limbo_adt = limbo_pick;
}


/* EN: Pass the named layouts once with the argument. AVM1 selects from its current tag.
 * RU: Передать именованные раскладки с аргументом. AVM1 выбирает по его текущему тегу. */
static void emit_pick_tuple(const As2LimboAdt *base)
{
    int input = pop();
    push(binding_read("_limbo"));
    push(input);
    emit_nil();
    for (unsigned i = 0; i < limbo_adts_count; ++i)
    {
        const As2LimboAdt *variant = limbo_adts + i;
        if (variant->base == base)
        {
            key_literal(variant->tag);
            adt_keys(variant);
            emit_array(3);
        }
    }
    emit_method_call("pickTuple", 2);
}


/* EN: Infer a tuple layout from a tagged value, or use one explicitly qualified case.
 * RU: Вывести раскладку кортежа из значения с тегом либо использовать явно указанный вариант. */
void emit_adt_member(const char *key, const char *member, const char *operation, unsigned count)
{
    const As2LimboAdt *adt = adt_named(key);
    if (!adt)
    {
        failed = 1;
        return;
    }
    if (adt->tagged)
    {
        char full[256];
        if (!qualified(full, sizeof(full), key, member))
        {
            failed = 1;
            return;
        }
        if (!*operation)
        {
            if (!strcmp(member, "toTuple") && count == 1 && !adt_named(full))
            {
                emit_pick_tuple(adt);
            }
            else
            {
                emit_adt_construct(full, count);
            }
            return;
        }
        adt = adt_named(full);
    }
    else if (!*operation)
    {
        operation = member;
    }
    else
    {
        failed = 1;
        return;
    }
    if (!adt || count != 1)
    {
        failed = 1;
        return;
    }
    adt_convert(adt, operation);
}
