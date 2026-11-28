/* Copyright (c) 2026 bhgv
 * EN: Verify local metadata and atomic named copy-back on the context owner.
 * RU: Проверка локальных метаданных и обратной записи по именам у владельца.
 */
#include "../../src/styxrpc/managed_values.h"
#include "flashvm/property.h"
#include "flashvm/styxrpc_module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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


/* [GC:] EN: Inspect a local image footer and verify the Object outlives the input.
 * RU: Проверить конец локального образа и независимость Object от входа. */
static int offline_description(FVM_Context *context, FVM_GCRootScope *roots)
{
    static const char declaration[] = "Local: module { };\n"; /* Bounded fixture declaration. */
    static const unsigned char raw[] = "DIM1\0\0\0\023\0\005Local" "Local: module { };\n"; /* Test declaration. */
    unsigned char image[256];
    StyxRpcDisBytes packed = {0};
    StyxRpcDisBytes empty = {0};
    StyxRpcDisBytes description = {raw, sizeof(raw) - 1};
    FVM_Value info, name, source;
    if (!styxrpc_dis_metadata_pack(empty, description, &packed) || packed.size > sizeof(image) - STYXRPC_DIS_INFO_TAIL)
    {
        free((void *)packed.data);
        return 0;
    }
    size_t length = packed.size;
    memcpy(image, packed.data, length);
    free((void *)packed.data);
    image[length] = 0;
    image[length + 1] = 0;
    image[length + 2] = 0;
    image[length + 3] = (unsigned char)length;
    memcpy(image + length + 4, STYXRPC_DIS_INFO_FOOTER, STYXRPC_DIS_INFO_TAIL - 4);
    if (fvm_styxrpc_dis_info(context, image, length + STYXRPC_DIS_INFO_TAIL, &info) != FVM_OK ||
        info.type != FVM_VALUE_OBJECT || fvm_gc_roots_add(roots, &info) != FVM_OK)
    {
        return 0;
    }
    image[STYXRPC_DIS_METADATA_HEADER] ^= 1; /* The held snapshot outlives corrupt caller storage. */
    return fvm_styxrpc_dis_info(context, image, length + STYXRPC_DIS_INFO_TAIL, &name) == FVM_INVALID_ARGUMENT &&
        fvm_styxrpc_dis_info(context, image, STYXRPC_DIS_INFO_TAIL - 1, &name) == FVM_OK &&
        name.type == FVM_VALUE_UNDEFINED && fvm_object_get(context, info.object, "name", &name) == FVM_OK &&
        name.type == FVM_VALUE_STRING && fvm_value_string_size(&name) == 5 && !memcmp(name.string, "Local", 5) &&
        fvm_object_get(context, info.object, "source", &source) == FVM_OK && source.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&source) == sizeof(declaration) - 1 &&
        !memcmp(source.string, declaration, sizeof(declaration) - 1);
}


/* EN: Run checks under one embedding context and release all roots.
 * RU: Выполнить проверки в контексте и освободить все корни. */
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
        copy_back(context, roots, objects) && check_alias(context, roots, objects) &&
        offline_description(context, roots);
    if (roots)
    {
        fvm_gc_roots_end(roots);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        fputs("named ADT destination, alias or local description check failed\n", stderr);
    }
    return ok ? 0 : 1;
}
