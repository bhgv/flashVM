/* Copyright (c) 2026 bhgv
 * EN: AS2 lowering for named records, type expressions and structural values.
 * RU: Понижение именованных записей, типов и структурных значений AS2.
 */

#define AS2_LIMBO_ADTS 32U  /* Declarations per source unit. */
#define AS2_LIMBO_FIELDS 8U /* Direct fields per named record or tuple constructor. */


/* EN: Remember one ADT in the current View compilation.
 * RU: Запомнить ADT текущей компиляции View. */
typedef struct As2LimboAdt
{
    char name[256];                     /* Case-sensitive declaration name. */
    char fields[AS2_LIMBO_FIELDS][256];  /* Own property names in constructor order. */
    unsigned count;                    /* Completed named field declarations. */
    As2LimboType layout;               /* Concatenated field types for ref ADT. */
    char tag[256];                      /* Variant name; empty for a plain declaration. */
    int tagged;                        /* Base declaration has no fixed wire layout. */
    const struct As2LimboAdt *base;      /* Base of a variant, or NULL. */
} As2LimboAdt;

static As2LimboAdt limbo_adts[AS2_LIMBO_ADTS]; /* Per-unit declaration table. */
static unsigned limbo_adts_count;            /* Completed declarations. */
static As2LimboAdt *limbo_pick;               /* Borrowed base under effective pick declarations. */
static As2LimboAdt *limbo_adt;                /* Borrowed current declaration, or NULL. */


/* EN: Test the next identifier by its exact length and bytes.
 * RU: Проверить следующий идентификатор по точным байтам и длине. */
int emit_word_ahead(const char *word)
{
    size_t length = strlen(word);
    if (length != (size_t)S_NextLen)
    {
        return 0;
    }
    for (size_t i = 0; i < length; ++i)
    {
        if (S_CurrentCh(S_NextPos + (long)i) != word[i])
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Return the byte after the next token and any intervening comments.
 * RU: Вернуть байт за следующим токеном и необязательными комментариями. */
static long next_word_offset(long at)
{
    for (;;)
    {
        int ch = S_CurrentCh(at);
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
        {
            ++at;
        }
        else if (ch == '/' && S_CurrentCh(at + 1) == '/')
        {
            do {
                ch = S_CurrentCh(++at);
            } while (ch > 0 && ch != '\r' && ch != '\n');
        }
        else
        {
            return at;
        }
    }
}

/* EN: Return the first byte after the next token and whitespace.
 * RU: Вернуть первый байт после следующего токена и пробелов. */
static int after_word(void)
{
    return S_CurrentCh(next_word_offset(S_NextPos + S_NextLen));
}


/* EN: Select the contextual limbo(type) expression without consuming it.
 * RU: Выбрать контекстное выражение limbo(type) без чтения токенов. */
int emit_type_ahead(void)
{
    return emit_word_ahead("limbo") && after_word() == '(';
}


/* EN: Select the declaration prefix name: before the View entry point.
 * RU: Выбрать префикс декларации name: перед точкой входа View. */
int emit_adt_ahead(void)
{
    return after_word() == ':';
}


/* EN: Find a completed record by its exact source name.
 * RU: Найти готовую декларацию по точному исходному имени. */
static const As2LimboAdt *adt_named(const char *key)
{
    for (unsigned i = 0; i < limbo_adts_count; ++i)
    {
        if (!strcmp(limbo_adts[i].name, key))
        {
            return limbo_adts + i;
        }
    }
    return NULL;
}


/* EN: Route a declared ADT's static member to its value conversion.
 * RU: Направить статический член объявленного ADT на преобразование значения. */
int emit_adt_conversion_ahead(const char *key)
{
    return emit_word_ahead(".") && adt_named(key);
}


/* EN: Stage one encoded type fragment into a bounded type.
 * RU: Добавить закодированный фрагмент к типу ограниченной длины. */
static void type_bytes(As2LimboType *type, const char *bytes, size_t length)
{
    if (length > AS2_LIMBO_SHAPE_BYTES - type->size)
    {
        failed = 1;
        return;
    }
    memcpy(type->bytes + type->size, bytes, length);
    type->size += length;
    type->bytes[type->size] = '\0';
}


/* EN: Append one syntax component to the type being built.
 * RU: Добавить один элемент синтаксиса к создаваемому типу. */
void emit_type_char(As2LimboType *type, char token)
{
    type_bytes(type, &token, 1);
}


/* EN: Construct one bounded qualified entry name for lookup or declaration.
 * RU: Собрать ограниченное квалифицированное имя для поиска или объявления. */
static int qualified(char *dest, size_t capacity, const char *key, const char *variant)
{
    int length = snprintf(dest, capacity, "%s.%s", key, variant);
    return length > 0 && (size_t)length < capacity;
}


/* EN: Resolve a primitive or an explicit reference to a declared ADT.
 * RU: Разрешить примитив или явную ссылку на объявленный ADT. */
void emit_type_name(As2LimboType *type, const char *key, const char *variant, int reference)
{
    char full[256];
    if (*variant)
    {
        if (!qualified(full, sizeof(full), key, variant))
        {
            failed = 1;
            return;
        }
        key = full;
    }
    const As2LimboAdt *adt = adt_named(key);
    if (adt && !adt->tagged)
    {
        if (reference)
        {
            type_bytes(type, "r[", 2);
        }
        else
        {
            emit_type_char(type, '(');
        }
        type_bytes(type, adt->layout.bytes, adt->layout.size);
        emit_type_char(type, reference ? ']' : ')');
        return;
    }
    if (reference || adt || *variant)
    {
        failed = 1;
        return;
    }
    const char *names[] = {"int", "big", "byte", "real", "string"};
    const char types[] = "ibyfs";
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (!strcmp(names[i], key))
        {
            emit_type_char(type, types[i]);
            return;
        }
    }
    failed = 1;
}


/* EN: Begin a list, array or channel shape using the consumed keyword.
 * RU: Начать форму списка, массива или канала по прочитанному слову. */
void emit_type_prefix(As2LimboType *type)
{
    char key[256];
    if (!name(key))
    {
        return;
    }
    emit_type_char(type, key[0]);
    emit_type_char(type, '[');
}


/* EN: Require the contextual word between a constructor and its type.
 * RU: Проверить контекстное слово между конструктором и типом. */
void emit_type_of(void)
{
    char key[256];
    if (!name(key) || strcmp(key, "of"))
    {
        failed = 1;
    }
}


/* EN: Emit the exact checked standalone element shape as a String.
 * RU: Записать проверенную форму одного элемента как String. */
void emit_type_literal(const As2LimboType *type)
{
    int value = values++;
    append("    %%v%d: string = const.string \"%s\"\n", value, type->bytes);
    push(value);
}


/* EN: Start a unique named declaration using the consumed identifier.
 * RU: Начать уникальную декларацию с прочитанным идентификатором. */
void emit_adt_begin(void)
{
    if (limbo_adts_count == AS2_LIMBO_ADTS)
    {
        failed = 1;
        return;
    }
    limbo_adt = limbo_adts + limbo_adts_count;
    memset(limbo_adt, 0, sizeof(*limbo_adt));
    if (!name(limbo_adt->name) || adt_named(limbo_adt->name))
    {
        failed = 1;
    }
}


/* EN: Stage the consumed field name before parsing its type.
 * RU: Запомнить прочитанное имя поля перед разбором его типа. */
void emit_adt_field(void)
{
    if (!limbo_adt || limbo_adt->count == AS2_LIMBO_FIELDS)
    {
        failed = 1;
        return;
    }
    char *field = limbo_adt->fields[limbo_adt->count];
    if (!name(field))
    {
        return;
    }
    if (limbo_pick && !strcmp(field, "tag"))
    {
        failed = 1;
    }
    for (unsigned i = 0; i < limbo_adt->count; ++i)
    {
        if (!strcmp(limbo_adt->fields[i], field))
        {
            failed = 1;
        }
    }
}


/* EN: Commit a complete field and retain its checked type for later use.
 * RU: Добавить готовое поле и сохранить проверенный тип для использования. */
void emit_adt_field_type(const As2LimboType *type)
{
    if (!failed)
    {
        type_bytes(&limbo_adt->layout, type->bytes, type->size);
        ++limbo_adt->count;
    }
}


/* EN: Make the checked declaration available to following terms.
 * RU: Сделать проверенную декларацию доступной последующим выражениям. */
void emit_adt_end(void)
{
    if (!failed && !limbo_pick)
    {
        if (!limbo_adt->count)
        {
            failed = 1;
        }
        else
        {
            ++limbo_adts_count;
        }
    }
    limbo_adt = NULL;
    limbo_pick = NULL;
}


/* EN: Emit an Array of exactly count values, even for a single number.
 * RU: Создать Array ровно из count значений, даже из одного числа. */
void emit_array(unsigned count)
{
    if (count > AS2_LIMBO_FIELDS)
    {
        failed = 1;
        return;
    }
    int items[AS2_LIMBO_FIELDS];
    for (unsigned i = count; i > 0; --i)
    {
        items[i - 1] = pop();
    }
    push(binding_read("_limbo"));
    for (unsigned i = 0; i < count; ++i)
    {
        push(items[i]);
    }
    emit_method_call("tuple", count);
}

/* EN: Emit a parenthesized tuple, preserving ordinary single-value grouping.
 * RU: Создать кортеж в скобках, сохранив обычную группировку одного значения. */
void emit_tuple(unsigned count)
{
    if (count != 1)
    {
        emit_array(count);
    }
}


/* EN: Push a fresh Array of the declared field names in source order.
 * RU: Поместить новый Array имён полей в порядке декларации. */
static void adt_keys(const As2LimboAdt *adt)
{
    for (unsigned i = 0; i < adt->count; ++i)
    {
        key_literal(adt->fields[i]);
    }
    emit_array(adt->count);
}


/* EN: Build a checked named Object from the already evaluated values.
 * RU: Создать проверенный именованный Object из вычисленных значений. */
static void adt_object(const As2LimboAdt *adt, int input)
{
    push(binding_read("_limbo"));
    adt_keys(adt);
    push(input);
    emit_method_call("record", 2);
    if (*adt->tag)
    {
        int object = pop();
        key_literal(adt->tag);
        int tag = pop();
        append("    as.member_set %%v%d, \"tag\", %%v%d\n", object, tag);
        push(object);
    }
}


/* EN: Emit a record with the declared arity, holding its captures in an Array.
 * RU: Создать запись с объявленным числом полей, удержав операнды в Array. */
void emit_adt_construct(const char *key, unsigned count)
{
    const As2LimboAdt *adt = adt_named(key);
    if (!adt || adt->tagged || adt->count != count)
    {
        failed = 1;
        return;
    }
    emit_array(count);
    int input = pop();
    adt_object(adt, input);
}


/* EN: Call the existing typed FIFO factory with exact shape and own keys.
 * RU: Вызвать создание типизированной очереди с точной формой и именами полей. */
static void adt_channel(const As2LimboAdt *adt, int capacity)
{
    As2LimboType type = {0};
    emit_type_char(&type, '(');
    type_bytes(&type, adt->layout.bytes, adt->layout.size);
    emit_type_char(&type, ')');
    push(binding_read("vfs"));
    int mode = values++;
    append("    %%v%d: i32 = const.i32 1\n", mode);
    push(mode);
    emit_type_literal(&type);
    push(capacity);
    adt_keys(adt);
    emit_method_call("chan", 4);
}


/* EN: Project a named ADT, rebuild its Object or open its local value channel.
 * RU: Спроецировать ADT, восстановить его Object или открыть канал значений. */
static void adt_convert(const As2LimboAdt *adt, const char *operation)
{
    int input = pop();
    if (!strcmp(operation, "fromTuple"))
    {
        adt_object(adt, input);
    }
    else if (!*adt->tag && !strcmp(operation, "channel"))
    {
        adt_channel(adt, input);
    }
    else if (!strcmp(operation, "toTuple"))
    {
        for (unsigned i = 0; i < adt->count; ++i)
        {
            push(input);
            emit_named_read(adt->fields[i]);
        }
        emit_array(adt->count);
    }
    else
    {
        failed = 1;
    }
}


/* EN: Build a fresh list right-to-left from operands already evaluated left-to-right.
 * RU: Построить новый список справа налево из уже вычисленных слева направо операндов. */
void emit_cons(unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
    {
        int tail = pop();
        int head = pop();
        push(binding_read("_limbo"));
        push(head);
        push(tail);
        emit_method_call("cons", 2);
    }
}


/* EN: Push the native nil value, which maps to AS null.
 * RU: Поместить нативный nil, который отображается в AS null. */
void emit_nil(void)
{
    push(binding_read("_limbo"));
    emit_method_call("cons", 0);
}

#include "emit_lim_pick.inc"
#include "emit_lim_table.inc"
