/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise local cell snapshots and leases after source teardown.
 * RU: Проверить снимки и аренды локальных ячеек после выгрузки источника.
 */
#include "../src/capi/variable_refs.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/extensions.h"
#include "flashvm/gc.h"
#include "flashvm/table.h"
#include "flashvm/transfer.h"
#include <cstdio>
#include <cstdlib>

namespace
{


/* EN: Make an object operand borrowing object until the receiver roots it.
 * RU: Сформировать операнд, заимствуя object до установки корня получателем. */
FVM_Value object_value(FVM_Object *object)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    return value;
}


/* EN: Make an exact small Number for the fixture.
 * RU: Сформировать точное небольшое значение Number для проверки. */
FVM_Value number(double number_value)
{
    FVM_Value value;
    fvm_value_number(&value, number_value);
    return value;
}


/* EN: Compare an observed number without invoking a conversion.
 * RU: Сравнить прочитанное число без запуска преобразований. */
bool is_number(const FVM_Value &value, double expected)
{
    return value.type == FVM_VALUE_NUMBER && value.number == expected;
}


/* [GC:] EN: Queue a live numeric entry, then copy its owning table before
 * overwriting the cell. The queue retains the reference beyond source teardown.
 * RU: Передать живую числовую запись и снимок таблицы до перезаписи ячейки.
 * Канал сохраняет ссылку после выгрузки источника. */
bool submit(FVM_Context *source, FVM_Channel *channel)
{
    FVM_Object *table = NULL;
    if (fvm_object_create(source, &table) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope keep_table(source, table);
    FVM_Object *graph = NULL;
    if (fvm_object_create(source, &graph) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope keep_graph(source, graph);
    const FVM_Value node = object_value(graph);
    const FVM_Value label = number(91);
    const FVM_Value replacement = number(42);
    const FVM_Value args[] = {object_value(table), number(7)};
    FVM_Value ref;
    return fvm_object_set(source, graph, "self", &node) == FVM_OK &&
        fvm_table_set_index(source, table, 7, &node) == FVM_OK &&
        fvm_object_set(source, table, "7", &label) == FVM_OK &&
        fvm_capture_variable_ref(source, NULL, 2, args, &ref, NULL) == FVM_OK &&
        fvm_channel_send_value(source, channel, &ref, 0) == FVM_OK &&
        fvm_channel_send_value(source, channel, args, 0) == FVM_OK &&
        fvm_table_set_index(source, table, 7, &replacement) == FVM_OK;
}


/* [GC:] EN: Check the copied graph, the current live value and failure
 * atomicity after the issuing context and channel retire their leases.
 * RU: Проверить копию графа, текущее живое значение и сохранение данных
 * при ошибке после закрытия исходного контекста и канала. */
bool consume(FVM_Context *target, FVM_Channel *channel)
{
    FVM_Value ref;
    if (fvm_channel_recv_value(target, channel, &ref, 0) != FVM_OK || !fvm_is_variable_ref(&ref))
    {
        return false;
    }
    FVM_ObjectRootScope keep_ref(target, ref.object);
    FVM_Value copy;
    if (fvm_channel_recv_value(target, channel, &copy, 0) != FVM_OK || copy.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_ObjectRootScope keep_copy(target, copy.object);
    FVM_Object *wrapper = NULL;
    if (fvm_extensions_wrap_channel(target, channel, &wrapper) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope keep_wrapper(target, wrapper);
    fvm_channel_close(channel);
    FVM_Value graph;
    FVM_Value self;
    FVM_Value value;
    unsigned long reclaimed;
    const FVM_Value capability = object_value(wrapper);
    return fvm_gc_collect(target, &reclaimed) == FVM_OK &&
        fvm_table_get_index(target, copy.object, 7, &graph) == FVM_OK && graph.type == FVM_VALUE_OBJECT &&
        fvm_object_get(target, graph.object, "self", &self) == FVM_OK &&
        self.type == FVM_VALUE_OBJECT && self.object == graph.object &&
        fvm_object_get(target, copy.object, "7", &value) == FVM_OK && is_number(value, 91) &&
        fvm_variable_ref_get(target, ref.object, &value) == FVM_OK && is_number(value, 42) &&
        fvm_variable_ref_set(target, ref.object, &capability) == FVM_UNSUPPORTED &&
        fvm_variable_ref_get(target, ref.object, &value) == FVM_OK && is_number(value, 42);
}
}


/* EN: Exercise a standalone native queue with independent context lifetimes.
 * RU: Проверить автономную нативную очередь с независимыми контекстами. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *source = NULL;
    FVM_Context *target = NULL;
    FVM_Channel *channel = NULL;
    bool passed = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &source) == FVM_OK && fvm_channel_create(&channel) == FVM_OK &&
        submit(source, channel);
    fvm_context_destroy(source);
    passed = passed && fvm_context_create(runtime, &target) == FVM_OK && consume(target, channel);
    fvm_context_destroy(target);
    fvm_channel_release(channel);
    fvm_runtime_destroy(runtime);
    if (!passed)
    {
        std::fputs("Local cell graph or post-teardown lease did not match\n", stderr);
    }
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
