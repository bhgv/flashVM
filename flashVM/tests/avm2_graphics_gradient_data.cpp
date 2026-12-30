/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise the shared gradient batch C ABI without any ABC or raster backend.
 * RU: Проверить общий C ABI градиентного пакета без ABC и растрового backend.
 */
#include "flashvm/graphics_data.h"
#include "flashvm/gc.h"
#include "flashvm/standard.h"
#include "../src/avm2/graphics_data_value.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/standard/base_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include <cstdio>

namespace
{
using namespace fvm_avm2;
using namespace fvm_movieclip_storage;


/* [GC:] EN: Create and pin a native Array with two own numeric entries.
 * RU: Создать и удержать нативный Array с двумя собственными числами. */
FVM_Object *array(FVM_Context *context, double first, double second)
{
    FVM_Object *value = 0;
    if (fvm_array_create_like(context, 0, 2, &value, true) != FVM_OK ||
        fvm_gc_pin(context, value) != FVM_OK ||
        fvm_array_store_own(context, value, 0, number(first)) != FVM_OK ||
        fvm_array_store_own(context, value, 1, number(second)) != FVM_OK)
    {
        return 0;
    }
    return value;
}


/* EN: Set a raw test selector in the native record, using the public-field index.
 * RU: Установить селектор тестовой нативной записи по индексу открытого поля. */
void selector(FVM_Object &record, GradientField field, const char *text)
{
    FVM_Value value;
    fvm_value_string(&value, text);
    record.indexed[graphics_data_slot(field)] = value;
}


/* EN: Read copied red channel of the first retained stop, not the input Array.
 * RU: Прочитать копию красного канала первой точки, а не исходный Array. */
bool first_red(FVM_Object *part, unsigned int red)
{
    FVM_Object *ramp = 0, *stops = 0;
    FVM_Value value;
    return private_object(part, "gradient", ramp) == FVM_OK &&
        private_object(ramp, "stops", stops) == FVM_OK && stops->indexed.size() == 2 &&
        field(stops->indexed.begin()->second.object, "r", value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER && value.number == red;
}


/* [GC:] EN: Create a rooted list with a gradient and triangle; validate
 * snapshots, work/ownership rejection and rollback of existing state.
 * RU: Удержать список градиента и треугольника, проверить копии, отклонение
 * по бюджету/владельцу и сохранение прежнего состояния. */
bool exercise(FVM_Context *context, FVM_Context *foreign)
{
    FVM_Object *clip = 0, *data = 0, *paths = 0;
    FVM_Value list, gradient, mesh, vertices, end;
    if (fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "gradient", 1, &clip) != FVM_OK ||
        fvm_gc_pin(context, clip) != FVM_OK || state(clip, data) != FVM_OK ||
        private_object(data, "paths", paths) != FVM_OK ||
        new_vector(context, VectorGraphicsDataType, 0, false, list) != FVM_OK ||
        fvm_gc_pin(context, list.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsGradientFill, gradient) != FVM_OK ||
        fvm_gc_pin(context, gradient.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsTrianglePath, mesh) != FVM_OK ||
        fvm_gc_pin(context, mesh.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsEndFill, end) != FVM_OK ||
        fvm_gc_pin(context, end.object) != FVM_OK ||
        new_vector(context, VectorNumberType, 6, false, vertices) != FVM_OK ||
        fvm_gc_pin(context, vertices.object) != FVM_OK)
    {
        return false;
    }
    FVM_Object *colors = array(context, 0xff0000, 0x0000ff);
    FVM_Object *alphas = array(context, 1, 1);
    FVM_Object *ratios = array(context, 0, 255);
    FVM_Object *foreign_colors = array(foreign, 0, 0);
    if (!colors || !alphas || !ratios || !foreign_colors)
    {
        return false;
    }
    selector(*gradient.object, GradientKind, "linear");
    selector(*gradient.object, GradientSpread, "pad");
    selector(*gradient.object, GradientInterpolation, "rgb");
    gradient.object->indexed[graphics_data_slot(GradientColors)] = object(colors);
    gradient.object->indexed[graphics_data_slot(GradientAlphas)] = object(alphas);
    gradient.object->indexed[graphics_data_slot(GradientRatios)] = object(ratios);
    gradient.object->indexed[graphics_data_slot(GradientMatrix)] = object(0);
    gradient.object->indexed[graphics_data_slot(GradientFocal)] = number(0);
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
    records->elements.push_back(gradient);
    records->elements.push_back(mesh);
    records->elements.push_back(end);
    if (fvm_graphics_clip_draw_data(context, clip, list.object, 10) != FVM_OK || paths->indexed.size() != 1)
    {
        return false;
    }
    FVM_Object *part = paths->indexed.begin()->second.object;
    colors->indexed[0] = number(0x0000ff);
    if (!first_red(part, 255) || fvm_gc_collect(context, 0) != FVM_OK || !first_red(part, 255))
    {
        return false;
    }
    // EN: Fail during gradient decode after staging one prior mesh.
    // RU: Отказ при декодировании градиента после подготовки предыдущего mesh.
    records->elements.clear();
    records->elements.push_back(mesh);
    records->elements.push_back(gradient);
    ratios->indexed[1] = number(-1);
    if (fvm_graphics_clip_draw_data(context, clip, list.object, 10) != FVM_INVALID_ARGUMENT || paths->indexed.size() != 1)
    {
        return false;
    }
    ratios->indexed[1] = number(255);
    gradient.object->indexed[graphics_data_slot(GradientColors)] = object(foreign_colors);
    const FVM_Result wrong_owner = fvm_graphics_clip_draw_data(context, clip, list.object, 10);
    gradient.object->indexed[graphics_data_slot(GradientColors)] = object(colors);
    const unsigned long old_limit = context->runtime->config.instruction_limit;
    context->runtime->config.instruction_limit = static_cast<unsigned long>(data->properties.size() + paths->indexed.size() + 11);
    const FVM_Result exhausted = fvm_graphics_clip_draw_data(context, clip, list.object, 10);
    context->runtime->config.instruction_limit = old_limit;
    FVM_Object *current = 0, *current_paths = 0;
    return wrong_owner == FVM_INVALID_ARGUMENT && exhausted == FVM_ERROR &&
        state(clip, current) == FVM_OK && current == data &&
        private_object(current, "paths", current_paths) == FVM_OK && current_paths == paths &&
        paths->indexed.size() == 1 && paths->indexed.begin()->second.object == part && first_red(part, 255);
}
}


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
        std::fputs("GraphicsGradientFill C ABI failed\n", stderr);
        return 1;
    }
    std::puts("GraphicsGradientFill C ABI: retained copy, ownership, work and rollback passed");
    return 0;
}
