/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify exact string ownership and loss-triggered background GC.
 * RU: Проверить точное владение строками и фоновую сборку по потере ссылок.
 */
#include "../src/core/runtime.hpp"
#include "../src/gc/common/value_buffer.hpp"
#include "flashvm/gc.h"
#include "flashvm/gc_roots.h"
#include "flashvm/stack.h"
#include "../ports/thread_port.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "GC string loss line %d: %s\n", __LINE__, #condition); exit(EXIT_FAILURE); } } while (0)
#define STRING_INDEX_TEST_COUNT 256U /* Distinct allocations, enough to exercise rotations and rehash. */


/* [GC:] EN: Test ascending insertion, permuted removal, stable index cells,
 * gaps and ownership after transfer. No actual string buffers are freed here.
 * RU: Проверить вставку по возрастанию, перемешанное снятие, стабильность
 * ячеек, промежутки и владение после обмена. Буферы строк не освобождаются. */
static void check_index()
{
    char bytes[STRING_INDEX_TEST_COUNT * 32];
    FVM_StringOwnership original, replacement;
    size_t *positions[STRING_INDEX_TEST_COUNT];
    bool live[STRING_INDEX_TEST_COUNT];
    for (size_t i = 0; i < STRING_INDEX_TEST_COUNT; ++i)
    {
        char *start = bytes + i * 32;
        positions[i] = &original.insert(reinterpret_cast<size_t>(start), 13, i);
        live[i] = true;
        CHECK(original.owner(start + 13) == start && !original.owner(start + 14));
    }
    CHECK(original.size() == STRING_INDEX_TEST_COUNT);
    original.swap(replacement);
    CHECK(original.empty() && !original.owner(bytes));
    CHECK(replacement.size() == STRING_INDEX_TEST_COUNT);
    for (size_t i = 0; i < STRING_INDEX_TEST_COUNT; ++i)
    {
        const size_t erased = (i * 73) % STRING_INDEX_TEST_COUNT;
        const size_t address = reinterpret_cast<size_t>(bytes + erased * 32);
        FVM_StringIndexEntry *entry = replacement.extract(address);
        CHECK(entry && &entry->second.index == positions[erased] && entry->second.index == erased);
        live[erased] = false;
        delete entry;
        CHECK(!replacement.extract(address));
        for (size_t j = 0; j < STRING_INDEX_TEST_COUNT; ++j)
        {
            const char *start = bytes + j * 32;
            CHECK(replacement.owner(start) == (live[j] ? start : 0));
            CHECK(replacement.owner(start + 13) == (live[j] ? start : 0));
            CHECK(!replacement.owner(start + 14));
            if (live[j])
            {
                const FVM_StringIndexEntry *indexed = replacement.get_entry(reinterpret_cast<size_t>(start));
                CHECK(indexed && &indexed->second.index == positions[j] && *positions[j] == j);
            }
        }
    }
    CHECK(replacement.empty() && !replacement.owner(bytes + 13));
}


/* [GC:] EN: Construct one fresh counted owned string, with embedded zero.
 * RU: Создать новую строку арены со счётной длиной и внутренним нулём. */
static FVM_Value owned(FVM_Context *context, unsigned short lead)
{
    unsigned short units[] = {lead, 0, 'x'};
    FVM_Value value;
    CHECK(fvm_value_string_utf16(context, units, 3, &value) == FVM_OK);
    CHECK(fvm_gc_owned_text(context, value) == value.string);
    return value;
}


/* [GC:] EN: Drive existing automatic queues at host turns, without submitting
 * new allocations. Verify the queue drains rather than rescanning in idle.
 * RU: Продвигать существующие фоновые очереди на тактах хоста без новых
 * выделений. Проверить завершение работы вместо обхода при простое. */
static void drain(FVM_Context *context)
{
    for (unsigned int turn = 0; turn < 3000 && !fvm_gc_background_idle(context); ++turn)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    CHECK(fvm_gc_background_idle(context));
}


/* [GC:] EN: Track a text slot across mode changes, same-allocation views,
 * foreign roots, swaps, removal and constant-time retirement.
 * RU: Учесть текст через смену режима, срезы одного выделения, внешние
 * корни, перестановки, удаление и снятие за постоянное время. */
static void check_dense(FVM_Context *context, const FVM_Value &text, const FVM_Value &view,
    const FVM_Value &foreign)
{
    unsigned long debt = 0;
    FVM_GCValueBuffer buffer;
    buffer.track_losses(&debt, context);
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_ARENA) == FVM_OK);
    buffer.push_back(text);
    buffer.push_back(foreign);
    buffer.push_back(view);
    buffer.set(2, text);
    CHECK(debt == 0);
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK);
    buffer.set(2, view);
    buffer.set(2, view);
    buffer.reverse();
    CHECK(debt == 0);
    buffer.pop_back(); /* Owned root. */
    CHECK(debt == 1);
    buffer.pop_back(); /* Foreign root. */
    CHECK(debt == 1);
    buffer.release_roots();
    CHECK(debt == 2);
    buffer.release_roots();
    CHECK(debt == 2);
}


/* [GC:] EN: Verify C root/stack retirement and checked property replacement
 * schedule the worker on loss of owned strings alone, including interior views.
 * RU: Проверить, что снятие корней C/стека и замена свойства будят фоновый
 * сборщик при утрате только строк, включая срезы. */
int main()
{
    check_index();
    FVM_Config cfg;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    CHECK(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    const FVM_Value text = owned(context, 'a');
    FVM_Value view, foreign, number;
    CHECK(fvm_value_string_bytes(&view, text.string + 1, 2) == FVM_OK);
    char bytes[] = "external";
    CHECK(fvm_value_string(&foreign, bytes) == FVM_OK);
    fvm_value_number(&number, 17);
    CHECK(!fvm_gc_owned_text(context, foreign));
    CHECK(fvm_gc_owned_text(context, view) == text.string);
    check_dense(context, text, view, foreign);

    FVM_GCRootScope *roots = 0;
    FVM_Stack *stack = 0;
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_ARENA) == FVM_OK);
    CHECK(fvm_gc_roots_begin(context, &roots) == FVM_OK);
    CHECK(fvm_gc_roots_add(roots, &foreign) == FVM_OK);
    CHECK(fvm_gc_roots_add(roots, &view) == FVM_OK);
    CHECK(fvm_stack_create(context, &stack) == FVM_OK);
    CHECK(fvm_stack_push(stack, &foreign) == FVM_OK);
    CHECK(fvm_stack_push(stack, &text) == FVM_OK);
    CHECK(fvm_stack_push(stack, &text) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(fvm_stack_pop(stack, 1) == FVM_OK);
    CHECK(!context->gc_background.loss_debt); /* Arena mode: no text collection. */
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(context->string_allocations.owner(view.string) == text.string);
    const size_t address = reinterpret_cast<size_t>(text.string);
    CHECK(fvm_stack_pop(stack, 1) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1);
    CHECK(fvm_stack_pop(stack, 1) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1);
    fvm_stack_destroy(stack);
    CHECK(fvm_gc_roots_end(roots) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 2 && !context->gc_allocations);
    CHECK(fvm_gc_background_idle(context)); /* Suspended. */
    CHECK(fvm_gc_mode(context, 100) == FVM_OK);
    CHECK(!fvm_gc_background_idle(context));
    drain(context);
    CHECK(!context->string_allocations.owner(reinterpret_cast<const char *>(address)));
    CHECK(!context->gc_background.loss_debt);

    /* A checked property keeps a new arena buffer until replacement. */
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    FVM_Value property = owned(context, 'b');
    CHECK(fvm_set_global(context, "text-only", &property) == FVM_OK);
    CHECK(fvm_get_global(context, "text-only", &property) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    /* C API string assignment copies its input. Test identity using the
     * checked internal store, then remove it through the public C API. */
    context->global->properties.set(fvm_detail::string("text-only"), property);
    CHECK(!context->gc_background.loss_debt && !context->gc_allocations);
    const size_t property_address = reinterpret_cast<size_t>(property.string);
    CHECK(fvm_set_global(context, "text-only", &number) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1 && !context->gc_allocations);
    CHECK(fvm_gc_mode(context, 100) == FVM_OK);
    drain(context);
    CHECK(!context->string_allocations.owner(reinterpret_cast<const char *>(property_address)));
    CHECK(context->strings.size() == context->string_allocations.size());
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    for (unsigned int turn = 0; turn < 1000; ++turn)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
    }
    fvm_gc_background_stats(context, &after);
    CHECK(before.submitted == after.submitted && before.completed == after.completed);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    puts("PASS string range ownership, traced loss, mode switch and clean turns");
    return EXIT_SUCCESS;
}
