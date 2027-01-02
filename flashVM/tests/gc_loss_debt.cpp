/* Copyright (c) 2027 bhgv
 * [GC:] EN: Collect on object-edge loss without new allocations or clean-turn scans.
 * RU: Собирать при потере ссылок без выделений и без обхода на чистых тактах.
 */
#include "../src/core/runtime.hpp"
#include "../src/gc/background/accept.hpp"
#include "../src/gc/common/bulk_property_loss.hpp"
#include "../src/gc/background/work.hpp"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "flashvm/native_lease.h"
#include "flashvm/stack.h"
#include "../ports/thread_port.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "GC loss line %d: %s\n", __LINE__, #condition); exit(EXIT_FAILURE); } } while (0)

/* EN: Return one live object from the owner. / RU: Получить объект у владельца. */
static FVM_Object *object(FVM_Context *context)
{
    FVM_Object *out = 0;
    CHECK(fvm_object_create(context, &out) == FVM_OK);
    return out;
}

#include "gc_native_registration_loss.inc"

/* [GC:] EN: Retire a live map with a mixture of managed objects, traced
 * text, borrowed strings and unchanged numeric slots. Replacement does not
 * charge unchanged edges or another view of the same allocation. Check
 * eventual worker reclamation after the last roots disappear.
 * RU: Снять живую таблицу со смесью объектов, собираемого текста,
 * заимствованных строк и чисел. Не учитывать сохранённые ссылки или другой
 * срез того же буфера. Проверить освобождение после снятия корней. */
static void bulk_tables(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    CHECK(fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK);
    FVM_Object *parent = object(context);
    CHECK(fvm_gc_pin(context, parent) == FVM_OK);
    FVM_Value lost, same, text, view, scalar, foreign;
    fvm_value_undefined(&lost);
    fvm_value_undefined(&same);
    lost.type = FVM_VALUE_OBJECT;
    lost.object = object(context);
    same.type = FVM_VALUE_OBJECT;
    same.object = object(context);
    const unsigned short units[] = {'a', 0, 'b'};
    CHECK(fvm_value_string_utf16(context, units, 3, &text) == FVM_OK);
    CHECK(fvm_value_string_bytes(&view, text.string + 1, 2) == FVM_OK);
    CHECK(fvm_value_string(&foreign, "borrowed") == FVM_OK);
    fvm_value_number(&scalar, 7);
    parent->properties.set("lost", lost);
    parent->properties.set("same", same);
    parent->properties.set("text", text);
    parent->properties.set("scalar", scalar);
    parent->properties.set("foreign", foreign);
    parent->indexed.set(1, same);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    const size_t initial = context->objects.size();
    CHECK(fvm_gc_owned_text(context, text) == text.string);
    FVM_GCPropertyValues<fvm_detail::string>::Map replacement;
    replacement["same"] = same;
    replacement["text"] = view;
    replacement["scalar"] = scalar;
    fvm_gc_swap_owned_table(context, parent->properties, replacement);
    replacement.clear();
    CHECK(context->gc_background.loss_debt == 1 && context->gc_allocations == 0);
    FVM_GCPropertyValues<unsigned long> staged;
    staged.set(1, same);
    fvm_gc_swap_owned_table(context, parent->indexed, staged);
    staged.clear();
    CHECK(context->gc_background.loss_debt == 1);
    fvm_gc_clear_owned_table(context, parent->properties);
    CHECK(context->gc_background.loss_debt == 3 && parent->properties.empty());
    fvm_gc_clear_owned_table(context, parent->properties);
    fvm_gc_clear_owned_table(context, parent->indexed);
    CHECK(context->gc_background.loss_debt == 4 && parent->indexed.empty());
    CHECK(context->gc_allocations == 0 && fvm_gc_background_idle(context));
    CHECK(fvm_gc_mode(context, 100) == FVM_OK);
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    for (unsigned int turn = 0; turn < 3000 && !fvm_gc_background_idle(context); ++turn)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    fvm_gc_background_stats(context, &after);
    CHECK(fvm_gc_background_idle(context) && context->gc_background.loss_debt == 0);
    CHECK(after.submitted == before.submitted + 1 && after.completed == before.completed + 1);
    CHECK(context->objects.size() + 2 == initial && !fvm_gc_owned_text(context, text));
    for (unsigned int i = 0; i < 256; ++i)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
    }
    fvm_gc_background_stats(context, &before);
    CHECK(before.submitted == after.submitted && before.completed == after.completed);
    fvm_context_destroy(context);
    puts("PASS bulk ownership loss, no clean-turn scan");
}


/* EN: Root children in own named entries and drop them without allocating.
 * RU: Удержать детей в свойствах и снять ссылки без новых выделений. */
int main()
{
    FVM_Config cfg;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    CHECK(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &runtime) == FVM_OK);
    bulk_tables(runtime);
    registrations(runtime);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    FVM_Object *parent = object(context);
    CHECK(fvm_gc_pin(context, parent) == FVM_OK);
    const unsigned int count = 1700;
    FVM_Object *last = 0;
    for (unsigned int i = 0; i < count; ++i)
    {
        char name[32];
        sprintf(name, "child%u", i);
        last = object(context);
        FVM_Value v;
        fvm_value_undefined(&v);
        v.type = FVM_VALUE_OBJECT;
        v.object = last;
        CHECK(fvm_object_set(context, parent, name, &v) == FVM_OK);
    }
    FVM_Value number;
    fvm_value_number(&number, 3);
    CHECK(fvm_object_set(context, parent, "plain", &number) == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    const size_t initial = context->objects.size();
    CHECK(fvm_gc_mode(context, 100) == FVM_OK);
    FVM_Value same;
    fvm_value_undefined(&same);
    same.type = FVM_VALUE_OBJECT;
    same.object = last;
    for (unsigned int i = 0; i < count; ++i)
    {
        CHECK(fvm_object_set(context, parent, "child1699", &same) == FVM_OK);
        CHECK(fvm_object_set(context, parent, "plain", &number) == FVM_OK);
        CHECK(fvm_gc_background_idle(context));
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
    }
    CHECK(context->gc_background.loss_debt == 0);
    FVM_Value nil;
    fvm_value_undefined(&nil);
    nil.type = FVM_VALUE_NULL;
    CHECK(fvm_gc_mode(context, FVM_GC_SUSPENDED) == FVM_OK);
    for (unsigned int i = 0; i < count; ++i)
    {
        char name[32];
        sprintf(name, "child%u", i);
        if (i & 1)
        {
            int deleted = 0;
            CHECK(fvm_object_delete(context, parent, name, &deleted) == FVM_OK && deleted);
        }
        else
        {
            CHECK(fvm_object_set(context, parent, name, &nil) == FVM_OK);
        }
    }
    CHECK(context->gc_allocations == 0 && context->gc_background.loss_debt == count);
    CHECK(fvm_gc_background_idle(context));
    CHECK(fvm_gc_step(context, 0) == FVM_OK && context->objects.size() == initial);
    CHECK(fvm_gc_mode(context, 100) == FVM_OK && !fvm_gc_background_idle(context));
    for (unsigned int turn = 0; turn < 3000 && !fvm_gc_background_idle(context); ++turn)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    CHECK(fvm_gc_background_idle(context));
    CHECK(context->objects.size() + count == initial);
    CHECK(context->gc_background.loss_debt == 0);
    FVM_GCBackgroundStats before, after;
    fvm_gc_background_stats(context, &before);
    for (unsigned int i = 0; i < count; ++i)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
    }
    fvm_gc_background_stats(context, &after);
    CHECK(before.submitted == after.submitted && before.completed == after.completed);
    CHECK(fvm_gc_unpin(context, parent) == FVM_OK && context->gc_background.loss_debt == 1);
    CHECK(!fvm_gc_background_idle(context));
    const size_t before_failure = context->objects.size();
    FVM_GCGraph *failed = new FVM_GCGraph(before_failure, parent->gc_slot, 0, 0, false);
    failed->lost = 1;
    failed->result = FVM_OUT_OF_MEMORY;
    CHECK(fvm_gc_commit_snapshot(context, failed, false) == FVM_OUT_OF_MEMORY);
    CHECK(context->objects.size() == before_failure && context->gc_background.loss_debt == 1 &&
        context->gc_background.retry_requested);
    /* [GC:] A single loss, far below the adaptive threshold, is enough on
     * the quiet owner turn. / Одной потери ниже порога достаточно в простое. */
    fvm_gc_background_stats(context, &before);
    for (unsigned int turn = 0; turn < 3000 && !fvm_gc_background_idle(context); ++turn)
    {
        CHECK(fvm_gc_background_step(context, 0) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    fvm_gc_background_stats(context, &after);
    CHECK(fvm_gc_background_idle(context) && context->gc_background.loss_debt == 0 &&
        context->objects.size() + 1 == before_failure && after.submitted == before.submitted + 1 &&
        after.completed == before.completed + 1 && after.workers == 2);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    puts("PASS allocation-free reference loss, suspension and clean turns");
    return EXIT_SUCCESS;
}
