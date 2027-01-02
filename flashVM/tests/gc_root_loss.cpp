/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise write-time root loss and background reclamation without allocations.
 * RU: Проверить учёт снятия корней и фоновое освобождение без новых выделений.
 */
#include "../src/core/runtime.hpp"
#include "../src/avm2/activation.hpp"
#include "../src/gc/common/value_buffer.hpp"
#include "../ports/thread_port.h"
#include "flashvm/gc.h"
#include "flashvm/avm1.h"
#include "flashvm/execution.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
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


/* EN: Append a normalized operation to an isolated verified-method fixture.
 * RU: Добавить нормализованную команду изолированного метода. */
static void instruction(FVM_AVM2Movie &movie, fvm_avm2::Opcode opcode, size_t index)
{
    fvm_avm2::Instruction ins = fvm_avm2::Instruction();
    ins.opcode = opcode;
    ins.index = index;
    movie.instructions.push_back(ins);
}


/* EN: Call methods without allocating managed objects. Check local and scope
 * retirement in the selected actual execution engine. The caller keeps the
 * arguments pinned, so loss charges are possible death, not proven death.
 * RU: Вызвать методы без новых управляемых объектов. Проверить снятие
 * локальных корней и областей в реально выбранном движке. Аргументы
 * закреплены вызывающим: учёт означает возможную, не доказанную смерть. */
static void check_activation(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    using namespace fvm_avm2;
    FVM_Context *context = 0;
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    const FVM_Value a = object(context);
    const FVM_Value b = object(context);
    CHECK(fvm_gc_pin(context, a.object) == FVM_OK);
    CHECK(fvm_gc_pin(context, b.object) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    {
        FVM_AVM2Movie movie;
        movie.entries.resize(1);
        Parameter parameter = Parameter();
        parameter.type = AnyType;
        parameter.klass = FVM_AVM2_NO_CLASS;
        movie.parameters.push_back(parameter);
        Method method = Method();
        method.klass = FVM_AVM2_NO_CLASS;
        method.enclosing = FVM_AVM2_NO_METHOD;
        method.lexical_class = FVM_AVM2_NO_CLASS;
        method.result = VoidType;
        method.result_class = FVM_AVM2_NO_CLASS;
        method.parameter_count = 1;
        method.required = 1;
        method.locals = 2;
        method.length = 1;
        movie.methods.push_back(method);
        instruction(movie, ReturnVoid, 0);
        method.first = 1;
        method.length = 3;
        method.stack = 1;
        method.scopes = 1;
        movie.methods.push_back(method);
        instruction(movie, GetLocal, 1);
        instruction(movie, PushScope, 0);
        instruction(movie, ReturnVoid, 0);

        FVM_ExecutionWorkScope work(context);
        Script script(context, movie, 0, a.object, work);
        FVM_Value out;
        FVM_Value number;
        fvm_value_number(&number, 3);
        const size_t available = 1024UL * 1024UL;
        CHECK(Activation::invoke(script, 0, a, 1, &b, available, 0, out) == FVM_OK);
        CHECK(context->gc_background.loss_debt == 2);
        CHECK(Activation::invoke(script, 0, number, 1, &number, available, 0, out) == FVM_OK);
        CHECK(context->gc_background.loss_debt == 2);
        CHECK(Activation::invoke(script, 1, a, 1, &b, available, 0, out) == FVM_OK);
        CHECK(context->gc_background.loss_debt == 6);
        CHECK(context->gc_allocations == 0);
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        CHECK(fvm_execution_get_stats(context, &stats) == FVM_OK);
        CHECK(!stats.fallbacks);
        CHECK(mode == FVM_EXECUTION_JIT ?
            stats.native_entries && !stats.interpreter_entries :
            stats.interpreter_entries && !stats.native_entries);
        CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK);
        const unsigned short units[] = {'t', 0, 'x'};
        FVM_Value text;
        CHECK(fvm_value_string_utf16(context, units, 3, &text) == FVM_OK);
        const unsigned long lost = context->gc_background.loss_debt;
        CHECK(Activation::invoke(script, 0, number, 1, &text, available, 0, out) == FVM_OK);
        CHECK(context->gc_background.loss_debt == lost + 1);
    }
    fvm_context_destroy(context);
}


/* EN: Exercise AVM1 persistent and private register overwrite in real modes.
 * Identical references and scalar writes do not create possible-death debt.
 * RU: Проверить перезапись постоянных и локальных регистров AVM1 в обоих
 * движках. Повтор той же ссылки и запись скаляров не создают долг. */
static void check_avm1_registers(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, mode, 0) == FVM_OK);
    const FVM_Value a = object(context);
    FVM_Value number, out;
    fvm_value_number(&number, 7);
    CHECK(fvm_set_global(context, "r", &a) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(fvm_exec_global_register(context, 1, 1, &a, &out) == FVM_OK);
    CHECK(fvm_exec_global_register(context, 1, 1, &a, &out) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 0);
    CHECK(fvm_exec_global_register(context, 1, 1, &number, &out) == FVM_OK);
    CHECK(fvm_exec_global_register(context, 1, 1, &number, &out) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    /* Push "r", GetVariable, StoreRegister 1, Pop; repeat the same reference. */
    const unsigned char same[] = {0x96,3,0,0,'r',0,0x1c,0x87,1,0,1,0x17,
        0x96,3,0,0,'r',0,0x1c,0x87,1,0,1,0x17,0};
    /* Replace that register with a primitive: one overwrite plus operand pop. */
    const unsigned char replace[] = {0x96,3,0,0,'r',0,0x1c,0x87,1,0,1,0x17,
        0x96,5,0,7,9,0,0,0,0x87,1,0,1,0x17,0};
    FVM_ExecutionStats before, after;
    before.struct_size = after.struct_size = sizeof(before);
    CHECK(fvm_execution_get_stats(context, &before) == FVM_OK);
    CHECK(fvm_avm1_execute(context, same, sizeof(same)) == FVM_OK);
    /* Two popped object operands and one private register retirement.
     * The identical register overwrite itself contributes nothing. */
    CHECK(context->gc_background.loss_debt == 3);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(fvm_avm1_execute(context, replace, sizeof(replace)) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 2);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    /* End with a live operand, and separately execute a pure numeric pop. */
    const unsigned char live[] = {0x96,3,0,0,'r',0,0x1c,0};
    const unsigned char scalar[] = {0x96,5,0,7,9,0,0,0,0x17,0};
    CHECK(fvm_avm1_execute(context, scalar, sizeof(scalar)) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 0);
    CHECK(fvm_avm1_execute(context, live, sizeof(live)) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    /* Swap and reordering are not releases. The surviving object root is charged
     * at frame retirement, not twice at swap and again at retirement. */
    const unsigned char swap[] = {0x96,3,0,0,'r',0,0x1c,0x96,5,0,7,9,0,0,0,0x4d,0};
    CHECK(fvm_avm1_execute(context, swap, sizeof(swap)) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK);
    /* String literal and Pop in the actual AVM1 engine. */
    const unsigned char text[] = {0x96,4,0,0,'h','i',0,0x17,0};
    CHECK(fvm_avm1_execute(context, text, sizeof(text)) == FVM_OK);
    CHECK(context->gc_background.loss_debt == 1);
    CHECK(fvm_execution_get_stats(context, &after) == FVM_OK);
    if (mode == FVM_EXECUTION_JIT)
    {
        CHECK(after.native_entries > before.native_entries && after.fallbacks == before.fallbacks);
    }
    else
    {
        CHECK(after.interpreter_entries > before.interpreter_entries && after.native_entries == before.native_entries);
    }
    fvm_context_destroy(context);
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
    check_activation(runtime, FVM_EXECUTION_INTERPRETER);
    check_avm1_registers(runtime, FVM_EXECUTION_INTERPRETER);
    if (fvm_jit_available())
    {
        check_activation(runtime, FVM_EXECUTION_JIT);
        check_avm1_registers(runtime, FVM_EXECUTION_JIT);
    }
    fvm_runtime_destroy(runtime);
    puts("PASS root and dense-buffer loss, cycle reclamation and clean owner turns");
    return EXIT_SUCCESS;
}
