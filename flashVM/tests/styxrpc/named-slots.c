/* Copyright (c) 2026 bhgv
 * EN: Verify named reference admission and atomic copy-back on the context owner.
 * RU: Проверка допуска именованных ссылок и атомарной обратной записи у владельца.
 */
#include "../../src/styxrpc/managed_values.h"
#include "flashvm/property.h"
#include <stdio.h>

static const char shape[] = "(r[i]r[i])"; /* Equal types at two distinct argument positions. */
static const unsigned char sites[] = "\001\001first\0\005\001second\0"; /* Exact verified site layout. */


/* [GC:] EN: Create a local Object, root it and populate one numeric own property.
 * RU: Создать локальный Object, удержать корнем и записать числовое свойство. */
static int make_object(FVM_Context *context, FVM_GCRootScope *roots, const char *name, double number,
    FVM_Value *object)
{
    FVM_Value value;
    fvm_value_undefined(object);
    if (fvm_object_create(context, &object->object) != FVM_OK)
    {
        return 0;
    }
    object->type = FVM_VALUE_OBJECT;
    fvm_value_number(&value, number);
    return fvm_gc_roots_add(roots, object) == FVM_OK &&
        fvm_object_set(context, object->object, name, &value) == FVM_OK;
}


/* EN: Check the exact numeric contents of a borrowed named slot.
 * RU: Проверить точное число в заимствованном именованном слоте. */
static int check(FVM_Context *context, FVM_Object *object, const char *name, double number)
{
    FVM_Value read;
    return fvm_object_get(context, object, name, &read) == FVM_OK &&
        read.type == FVM_VALUE_NUMBER && read.number == number;
}


/* [GC:] EN: Stage two writes. A read-only second destination must preserve the first.
 * RU: Подготовить две записи. Второе поле только для чтения должно сохранить первое. */
static int copy_back(FVM_Context *context, FVM_GCRootScope *roots, FVM_Value *objects)
{
    FVM_StyxRef slots[2] = {0};
    FVM_StyxRefs refs = {.definitions = slots, .capacity = 2, .graph = 1, .names = {sites, sizeof(sites) - 1}};
    unsigned char buffer[64];
    size_t used;
    if (!fvm_styxrpc_values_encode_at(context, roots, &refs, shape, 0, objects, 2, buffer, sizeof(buffer), &used) ||
        refs.count != 2 ||
        fvm_object_set_property_flags(context, objects[1].object, "second", FVM_PROPERTY_READ_ONLY, 0) != FVM_OK)
    {
        return 0;
    }
    fvm_value_number(slots[0].updated, 11);
    fvm_value_number(slots[1].updated, 22);
    slots[0].changed = 1;
    slots[1].changed = 1;
    return !fvm_styxrpc_refs_commit(context, &refs) &&
        check(context, objects[0].object, "first", 1) && check(context, objects[1].object, "second", 2) &&
        fvm_object_set_property_flags(context, objects[1].object, "second", 0, FVM_PROPERTY_READ_ONLY) == FVM_OK &&
        fvm_styxrpc_refs_commit(context, &refs) &&
        check(context, objects[0].object, "first", 11) && check(context, objects[1].object, "second", 22);
}


/* [GC:] EN: Refuse a named alias whose two positions select different fields.
 * RU: Отклонить именованный алиас с разными полями на двух позициях. */
static int check_alias(FVM_Context *context, FVM_GCRootScope *roots, FVM_Value *objects)
{
    FVM_StyxRef slots[2] = {0};
    FVM_StyxRefs refs = {.definitions = slots, .capacity = 2, .graph = 1, .names = {sites, sizeof(sites) - 1}};
    unsigned char buffer[64];
    size_t used;
    FVM_Value second;
    fvm_value_number(&second, 2);
    objects[1] = objects[0];
    return fvm_object_set(context, objects[0].object, "second", &second) == FVM_OK &&
        !fvm_styxrpc_values_encode_at(context, roots, &refs, shape, 0, objects, 2, buffer, sizeof(buffer), &used);
}


/* EN: Run both checks under one embedding context and release all roots.
 * RU: Выполнить обе проверки в контексте и освободить все корни. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL;
    FVM_GCRootScope *roots = NULL;
    FVM_Value objects[2];
    int ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_gc_roots_begin(context, &roots) == FVM_OK &&
        make_object(context, roots, "first", 1, objects) &&
        make_object(context, roots, "second", 2, objects + 1) &&
        copy_back(context, roots, objects) && check_alias(context, roots, objects);
    if (roots)
    {
        fvm_gc_roots_end(roots);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        fputs("named ADT destination or alias check failed\n", stderr);
    }
    return ok ? 0 : 1;
}
