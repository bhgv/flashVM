/* Copyright (c) 2026 bhgv
 * EN: Copy typed Dictionary keys and values without visiting native metadata or invoking script.
 * RU: Копировать типизированные ключи и значения Dictionary без вывода метаданных или вызова скрипта.
 */


/* EN: Name one entry using a distinct spelling for each key type. Long or
 * nonprintable strings get a stable entry label and remain visible in the key row.
 * RU: Подписать запись с учётом типа ключа. Для длинных и непечатных строк
 * использовать постоянную подпись, само значение оставить в строке key. */
static void dictionary_name(Watch *watch, const FVM_Value *pair,
    const FVM_Value *key, char *name, size_t capacity)
{
    switch (key->type)
    {
    case FVM_VALUE_NUMBER:
        snprintf(name, capacity, "[%.17g]", key->number == 0 ? 0.0 : key->number);
        break;
    case FVM_VALUE_BOOLEAN:
        snprintf(name, capacity, "[%s]", key->boolean ? "true" : "false");
        break;
    case FVM_VALUE_NULL:
        snprintf(name, capacity, "[null]");
        break;
    case FVM_VALUE_UNDEFINED:
        snprintf(name, capacity, "[undefined]");
        break;
    case FVM_VALUE_OBJECT:
        snprintf(name, capacity, "[Object #%lu]", fvm_debug_watch_identity(watch->context, key->object));
        break;
    case FVM_VALUE_STRING:
    {
        size_t length = fvm_value_string_size(key), i = 0;
        for (; i < length && length <= WATCH_TEXT - 4; ++i)
        {
            unsigned char byte = (unsigned char)key->string[i];
            if (byte < 32 || byte == 127 || byte == '"' || byte == '\\')
            {
                break;
            }
        }
        if (i == length)
        {
            snprintf(name, capacity, "[\"%.*s\"]", (int)length, key->string);
        }
        else
        {
            snprintf(name, capacity, "[String #%lu]", fvm_debug_watch_identity(watch->context, pair->object));
        }
        break;
    }
    default:
        snprintf(name, capacity, "[Entry #%lu]", fvm_debug_watch_identity(watch->context, pair->object));
        break;
    }
}


/* EN: Copy dictionary pairs within the page budgets, clearing exact at the raw cursor limit.
 * RU: Копировать пары словаря в пределах страницы, сбрасывая точность на пределе смещения. */
static unsigned long dictionary_fields(Watch *watch, unsigned int id, FVM_Object *object,
    unsigned long cursor, unsigned int field_limit, unsigned int scan_limit, WatchFields segment, int *exact)
{
    unsigned int scanned = 0, captured = 0;
    const void *next = NULL; /* [GC:] Borrowed only for this stopped-owner page. */
    if (segment == WATCH_NAMED)
    {
        return 0;
    }
    while (cursor < FVM_DEBUG_WATCH_CURSOR_MAX && scanned++ < scan_limit && captured < field_limit)
    {
        unsigned long previous = cursor;
        FVM_Value key, pair;
        char name[WATCH_TEXT + 1];
        int found = fvm_debug_dictionary_next(object, &cursor, &next, &key, &pair);
        if (!found)
        {
            return 0;
        }
        if (found < 0)
        {
            continue;
        }
        dictionary_name(watch, &pair, &key, name, sizeof(name));
        field_kind(watch, 'o', id, name, strlen(name), &pair, 1);
        if (watch->full)
        {
            return previous;
        }
        ++captured;
    }
    if (cursor >= FVM_DEBUG_WATCH_CURSOR_MAX)
    {
        *exact = 0;
        return 0;
    }
    return cursor;
}


/* [GC:] EN: Project two real typed fields from a pair held by this snapshot.
 * RU: Показать два типизированных поля пары, удерживаемой этим снимком. */
static unsigned long dictionary_pair_fields(Watch *watch, unsigned int id, FVM_Object *object,
    unsigned long cursor, WatchFields segment, int *exact)
{
    FVM_Value key, value;
    if (segment == WATCH_INDEXED)
    {
        return 0;
    }
    if (!fvm_debug_dictionary_pair(object, &key, &value))
    {
        *exact = 0;
        return 0;
    }
    if (cursor == 0)
    {
        field(watch, 'o', id, "key", sizeof("key") - 1, &key);
        if (watch->full)
        {
            return 0;
        }
    }
    if (cursor <= 1)
    {
        field(watch, 'o', id, "value", sizeof("value") - 1, &value);
        return watch->full ? 1 : 0;
    }
    return 0;
}
