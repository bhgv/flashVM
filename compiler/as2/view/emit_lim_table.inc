/* Copyright (c) 2026 bhgv
 * EN: Recognize and lower hybrid Table literals in AS2 View.
 * RU: Распознавать и понижать литералы гибридного Table в AS2 View.
 */

/* EN: Keep table, readonly and const contextual for existing AS bindings.
 * RU: Сохранить table, readonly и const контекстными для существующих имён AS. */
int emit_table_ahead(void)
{
    if (emit_word_ahead("table"))
    {
        return after_word() == '{';
    }
    if (!emit_word_ahead("readonly"))
    {
        return 0;
    }
    long at = next_word_offset(S_NextPos + S_NextLen);
    const char keyword[] = "table";
    for (unsigned i = 0; i < sizeof(keyword) - 1; ++i)
    {
        if (S_CurrentCh(at++) != keyword[i])
        {
            return 0;
        }
    }
    return S_CurrentCh(next_word_offset(at)) == '{';
}


/* EN: Distinguish the const modifier from the bare key const.
 * RU: Отличить модификатор const от ключа с именем const. */
int emit_const_key_ahead(void)
{
    return emit_word_ahead("const") && after_word() != ':';
}

/* EN: Stage the literal factory and whole-container policy before its captured entries.
 * RU: Подготовить фабрику и политику контейнера до вычисления его элементов. */
void emit_table_start(int readonly)
{
    push(binding_read("_limbo"));
    emit_boolean(readonly);
}


/* EN: Push the exact consumed identifier as the name of a Table entry.
 * RU: Поместить прочитанный идентификатор как точное имя элемента Table. */
void emit_table_name(void)
{
    char key[256];
    if (name(key))
    {
        key_literal(key);
    }
}


/* EN: Finish the literal using the ordered descriptors on the operand stack.
 * RU: Завершить литерал по упорядоченным описателям на стеке операндов. */
void emit_table_end(unsigned count)
{
    emit_array(count);
    emit_method_call("table", 2);
}
