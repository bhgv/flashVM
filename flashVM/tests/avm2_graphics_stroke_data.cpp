/* Copyright (c) 2026 bhgv
 * [GC:] EN: Headless native stroke batch and rollback on nested ownership/work failure.
 * RU: Нативный пакет обводок без растра и откат при ошибке владельца/бюджета.
 */
#include "flashvm/graphics_data.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "../src/avm2/graphics_data_value.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include <cstdio>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;


/* EN: Set the native string slot, independent of script construction.
 * RU: Задать строковый слот независимо от конструктора скрипта. */
void selector(FVM_Object &record, StrokeField field, const char *name)
{
    FVM_Value value;
    fvm_value_string(&value, name);
    record.indexed[graphics_data_slot(field)] = value;
}


/* EN: Inspect numeric retained drawing metadata, not record fields.
 * RU: Проверить числовые метаданные рисования, а не поля записи. */
bool equal(FVM_Object *record, const char *name, double expected)
{
    FVM_Value value;
    return field(record, name, value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER && value.number == expected;
}


/* [GC:] EN: Create owned native records and verify the C ABI with no ABC.
 * RU: Создать принадлежащие контексту записи и проверить C ABI без ABC. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    FVM_Object *clip = 0, *data = 0, *paths = 0;
    FVM_Value list, stroke, solid, mesh, vertices, other;
    if (fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "stroke", 1, &clip) != FVM_OK ||
        fvm_gc_pin(context, clip) != FVM_OK || state(clip, data) != FVM_OK ||
        private_object(data, "paths", paths) != FVM_OK ||
        new_vector(context, VectorGraphicsDataType, 0, false, list) != FVM_OK ||
        fvm_gc_pin(context, list.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsStroke, stroke) != FVM_OK ||
        fvm_gc_pin(context, stroke.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsSolidFill, solid) != FVM_OK ||
        fvm_gc_pin(context, solid.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsTrianglePath, mesh) != FVM_OK ||
        fvm_gc_pin(context, mesh.object) != FVM_OK ||
        new_vector(context, VectorNumberType, 6, false, vertices) != FVM_OK ||
        fvm_gc_pin(context, vertices.object) != FVM_OK ||
        new_library_value(foreign, NativeGraphicsSolidFill, other) != FVM_OK ||
        fvm_gc_pin(foreign, other.object) != FVM_OK)
    {
        return false;
    }
    solid.object->indexed[LibraryFirst] = number(0xaabbcc);
    solid.object->indexed[LibrarySecond] = number(0.75);
    stroke.object->indexed[graphics_data_slot(StrokeThickness)] = number(6);
    FVM_Value hint;
    fvm_value_boolean(&hint, true);
    stroke.object->indexed[graphics_data_slot(StrokeHinting)] = hint;
    selector(*stroke.object, StrokeScale, "none");
    selector(*stroke.object, StrokeCap, "square");
    selector(*stroke.object, StrokeJoin, "miter");
    stroke.object->indexed[graphics_data_slot(StrokeMiter)] = number(5);
    stroke.object->indexed[graphics_data_slot(StrokeFill)] = solid;
    const double points[] = {0, 0, 40, 0, 0, 40};
    for (size_t i = 0; i < 6; ++i)
    {
        vector_value(context, vertices)->elements.set(i, number(points[i]));
    }
    mesh.object->indexed[LibraryFirst] = vertices;
    FVM_Value culling;
    fvm_value_string(&culling, "none");
    mesh.object->indexed[LibraryFourth] = culling;
    VectorValue *records = vector_value(context, list);
    records->elements.push_back(stroke);
    records->elements.push_back(mesh);
    if (fvm_graphics_clip_draw_data(context, clip, list.object, 10) != FVM_OK ||
        paths->indexed.size() != 1)
    {
        return false;
    }
    FVM_Object *part = paths->indexed.begin()->second.object;
    stroke.object->indexed[graphics_data_slot(StrokeThickness)] = number(30);
    solid.object->indexed[LibraryFirst] = number(0);
    if (!equal(part, "width", 6) || !equal(part, "lineRgb", 0xaabbcc) ||
        !equal(part, "lineAlpha", 75) || !equal(part, "lineMiterLimit", 5) ||
        !equal(part, "linePixelHinting", 1) || fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    records->elements.clear();
    records->elements.push_back(mesh);
    records->elements.push_back(stroke);
    stroke.object->indexed[graphics_data_slot(StrokeFill)] = other;
    const FVM_Result wrong_owner = fvm_graphics_clip_draw_data(context, clip, list.object, 10);
    stroke.object->indexed[graphics_data_slot(StrokeFill)] = solid;
    const unsigned long old_limit = context->runtime->config.instruction_limit;
    // EN: Stage the triangle and exhaust the extra nested-fill charge.
    // RU: Подготовить треугольник и исчерпать дополнительную плату за вложение.
    context->runtime->config.instruction_limit =
        static_cast<unsigned long>(data->properties.size() + paths->indexed.size() + 8);
    const FVM_Result exhausted = fvm_graphics_clip_draw_data(context, clip, list.object, 10);
    context->runtime->config.instruction_limit = old_limit;
    FVM_Object *current = 0, *current_paths = 0;
    return wrong_owner == FVM_INVALID_ARGUMENT && exhausted == FVM_ERROR &&
        state(clip, current) == FVM_OK && current == data &&
        private_object(current, "paths", current_paths) == FVM_OK && current_paths == paths &&
        paths->indexed.size() == 1 && paths->indexed.begin()->second.object == part &&
        equal(data, "width", 6) && equal(part, "width", 6) && equal(part, "lineRgb", 0xaabbcc);
}
}


/* EN: Run independent owner contexts and release all pins on destruction.
 * RU: Запустить независимые контексты и освободить закрепления при уничтожении. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    const bool ready = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_create(runtime, &foreign) == FVM_OK;
    const bool result = ready && exercise(context, foreign);
    if (foreign)
    {
        fvm_context_destroy(foreign);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (!result)
    {
        std::fputs("GraphicsStroke C ABI failed\n", stderr);
        return 1;
    }
    std::puts("GraphicsStroke C ABI: retained copy, ownership, work and rollback passed");
    return 0;
}
