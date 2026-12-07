/* Copyright (c) 2026 bhgv
 * EN: Check Table methods, graph restoration and the Re wrapper via normal VM calls.
 * RU: Проверить методы Table, восстановление графа и Re штатными вызовами VM.
 */
#include "flashvm/standard.h"
#include "flashvm/gc.h"
#include "flashvm/serialization.h"
#include "flashvm/table.h"
#include "flashvm/value.h"
#include <cstdio>


/* EN: Compare a native numeric result to the expected exact value.
 * RU: Сравнить числовой результат с точным ожидаемым значением. */
static bool number(const FVM_Value &value, double expected)
{
    return value.type == FVM_VALUE_NUMBER && value.number == expected;
}


/* [GC:] EN: Keep numeric/string keys distinct through table lookups and a native graph copy.
 * RU: Сохранить различие числовых и строковых ключей при поиске и копировании графа. */
static bool table_methods(FVM_Context *context)
{
    FVM_Value key, value, result;
    FVM_Object *table = 0;
    fvm_value_number(&value, 42);
    if (fvm_construct(context, "Table", 0, 0, &table) != FVM_OK || fvm_gc_pin(context, table) != FVM_OK ||
        fvm_table_set_index(context, table, 2, &value) != FVM_OK)
    {
        return false;
    }
    fvm_value_number(&key, 2);
    if (fvm_object_call(context, table, "isKey", 1, &key, &result) != FVM_OK || !result.boolean ||
        fvm_value_string(&key, "2") != FVM_OK ||
        fvm_object_call(context, table, "isKey", 1, &key, &result) != FVM_OK || result.boolean)
    {
        return false;
    }
    fvm_value_undefined(&value);
    if (fvm_object_set(context, table, "2", &value) != FVM_OK ||
        fvm_object_call(context, table, "isKey", 1, &key, &result) != FVM_OK || !result.boolean ||
        fvm_object_call(context, table, "keys", 0, 0, &result) != FVM_OK ||
        fvm_object_get(context, result.object, "length", &value) != FVM_OK || !number(value, 2))
    {
        return false;
    }
    FVM_Value interval[2];
    fvm_value_number(interval, 1);
    fvm_value_number(interval + 1, 3);
    if (fvm_object_call(context, table, "slice", 2, interval, &result) != FVM_OK ||
        fvm_table_get_index(context, result.object, 2, &value) != FVM_OK || !number(value, 42) ||
        fvm_object_call(context, table, "iterator", 0, 0, &result) != FVM_OK)
    {
        return false;
    }
    FVM_Object *cursor = result.object;
    if (fvm_gc_pin(context, cursor) != FVM_OK ||
        fvm_object_call(context, cursor, "next", 0, 0, &result) != FVM_OK ||
        fvm_table_get_index(context, result.object, 1, &value) != FVM_OK || !number(value, 42) ||
        fvm_object_call(context, cursor, "next", 0, 0, &result) != FVM_OK || result.type != FVM_VALUE_OBJECT ||
        fvm_object_call(context, cursor, "next", 0, 0, &result) != FVM_OK || result.type != FVM_VALUE_UNDEFINED)
    {
        return false;
    }
    fvm_gc_unpin(context, cursor);
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = table;
    unsigned char *image = 0;
    size_t size = 0;
    if (fvm_value_serialize(context, &value, &image, &size) != FVM_OK)
    {
        return false;
    }
    FVM_Result restored = fvm_value_deserialize(context, image, size, &result);
    fvm_serialized_free(image);
    fvm_gc_unpin(context, table);
    return restored == FVM_OK && fvm_object_call(context, result.object, "isKey", 1, &key, &value) == FVM_OK &&
        value.type == FVM_VALUE_BOOLEAN && value.boolean;
}


/* EN: Check the regex constructor, byte span and a failed search.
 * RU: Проверить конструктор, байтовое смещение и поиск без совпадения. */
static bool regular_expressions(FVM_Context *context)
{
    FVM_Object *expression = 0;
    FVM_Value pattern, text, span, value;
    return fvm_value_string(&pattern, "ab+c") == FVM_OK &&
        fvm_construct(context, "Re", 1, &pattern, &expression) == FVM_OK &&
        fvm_value_string(&text, "--abbbc--") == FVM_OK &&
        fvm_object_call(context, expression, "exec", 1, &text, &span) == FVM_OK &&
        span.type == FVM_VALUE_OBJECT && fvm_object_get(context, span.object, "index", &value) == FVM_OK &&
        number(value, 2) && fvm_object_get(context, span.object, "length", &value) == FVM_OK && number(value, 5) &&
        fvm_value_string(&text, "ac") == FVM_OK &&
        fvm_object_call(context, expression, "test", 1, &text, &value) == FVM_OK &&
        value.type == FVM_VALUE_BOOLEAN && !value.boolean;
}


/* EN: Exercise both APIs in a fresh standard context; release all test resources on exit.
 * RU: Проверить оба API в новом стандартном контексте и освободить ресурсы теста. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    const bool ready = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK;
    const bool table = ready && table_methods(context);
    const bool regex = ready && regular_expressions(context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!table || !regex)
    {
        std::fprintf(stderr, "Table methods: %s. Re methods: %s.\n", table ? "passed" : "failed",
            regex ? "passed" : "failed");
        return 1;
    }
    return 0;
}
