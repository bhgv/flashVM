/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise write-time root loss and background reclamation without allocations.
 * RU: Проверить учёт снятия корней и фоновое освобождение без новых выделений.
 */
#include "../src/core/runtime.hpp"
#include "../src/gc/common/value_buffer.hpp"
#include "../ports/thread_port.h"
#include "flashvm/gc.h"
#include "flashvm/gc_roots.h"
#include "flashvm/stack.h"
#include "flashvm/property.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "GC root loss line %d: %s\n", __LINE__, #condition); exit(EXIT_FAILURE); } } while (0)


/* EN: Return a newly allocated object in the owner context.
 * RU: Вернуть вновь созданный объект контекста владельца. */
static FVM_Value object(FVM_Context *context)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    CHECK(fvm_object_create(context, &value.object) == FVM_OK);
    return value;
}


/* EN: Check exact counts for buffer mutation and constant-time root unlink.
 * RU: Проверить точный учёт изменений буфера и снятие корней за постоянное время. */
static void check_buffer(const FVM_Value &a, const FVM_Value &b)
{
    FVM_GCValueBuffer buffer;
    unsigned long debt = 0;
    buffer.track_losses(&debt);
    FVM_Value number;
    fvm_value_number(&number, 7);
    buffer.push_back(a);
    buffer.push_back(number);
    buffer.push_back(b);
    buffer.set(0, a);
    buffer.reverse();
    CHECK(debt == 0);
    buffer.set(0, number);
    CHECK(debt == 1);
    buffer.resize(2);
    CHECK(debt == 2);
    buffer.push_back(a);
    buffer.clear();
    CHECK(debt == 3);
    buffer.push_back(a);
    buffer.push_back(b);
    buffer.release_roots();
    CHECK(debt == 5);
    buffer.release_roots();
    CHECK(debt == 5);
}


/* EN: Create one unreachable cycle and two independent values, then remove
 * only their roots while allocations are zero. Observe automatic worker GC.
 * RU: Создать недостижимый цикл и два независимых значения, снять только
 * корни без новых выделений и наблюдать автоматическую фоновую сборку. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    FVM_Value a = object(context);
    FVM_Value b = object(context);
    FVM_Value c = object(context);
    FVM_Value d = object(context);
    CHECK(fvm_object_set(context, a.object, "b", &b) == FVM_OK);
    CHECK(fvm_object_set(context, b.object, "a", &a) == FVM_OK);
    check_buffer(a, b);
    FVM_GCRootScope *roots = 0;
    FVM_GCRootScope *numeric = 0;
    CHECK(fvm_gc_roots_begin(context, &roots) == FVM_OK);
    CHECK(fvm_gc_roots_add(roots, &a) == FVM_OK);
    CHECK(fvm_gc_roots_begin(context, &numeric) == FVM_OK);
    FVM_Value number;
    fvm_value_number(&number, 42);
    CHECK(fvm_gc_roots_add(numeric, &number) == FVM_OK);
    FVM_Stack *stack = 0;
    CHECK(fvm_stack_create(context, &stack) == FVM_OK);
    CHECK(fvm_stack_push(stack, &c) == FVM_OK);
    CHECK(fvm_stack_push(stack, &d) == FVM_OK);
    CHECK(fvm_stack_push(stack, &number) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    const size_t initial = context->objects.size();
    CHECK(context->gc_allocations == 0 && context->gc_background.loss_debt == 0);
    CHECK(fvm_gc_roots_end(numeric) == FVM_OK);
    CHECK(fvm_stack_pop(stack, 1) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 0);
    CHECK(fvm_stack_pop(stack, 1) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1);
    fvm_stack_destroy(stack);
    CHECK(context->gc_background.loss_debt == 2);
    CHECK(fvm_gc_roots_end(roots) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 3 && context->gc_allocations == 0);
    CHECK(fvm_gc_background_idle(context)); /* Suspended. */
    CHECK(fvm_gc_mode(context, 100) == FVM_OK);
    CHECK(!fvm_gc_background_idle(context));
    for (unsigned int turn = 0; turn < 3000 && !fvm_gc_background_idle(context); ++turn)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    CHECK(fvm_gc_background_idle(context));
    CHECK(context->objects.size() + 4 == initial && context->gc_background.loss_debt == 0);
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
    puts("PASS root and dense-buffer loss, cycle reclamation and clean owner turns");
    return EXIT_SUCCESS;
}
