/* Copyright (c) 2026 bhgv
 * EN: Verify atomic append to live typed GraphicsPath command/data vectors.
 * RU: Проверить атомарное добавление в живые типизированные векторы GraphicsPath.
 */
#include "flashvm/graphics_path.h"
#include "flashvm/gc.h"
#include "flashvm/graphics_data.h"
#include "flashvm/standard.h"
#include "flashvm/scene3d.h"
#include "../src/avm2/library_values.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/vector_value.hpp"
#include <cstdio>
#include <limits>
#include <vector>

namespace
{
using namespace fvm_avm2;

/* [GC:] EN: Create and root both numeric vectors; each has its own identity.
 * RU: Создать и удержать оба численных вектора; каждый имеет свою идентичность. */
bool vectors(FVM_Context *context, FVM_Value &commands, FVM_Value &data)
{
    return new_vector(context, VectorIntType, 0, false, commands) == FVM_OK &&
        fvm_gc_pin(context, commands.object) == FVM_OK &&
        new_vector(context, VectorNumberType, 0, false, data) == FVM_OK &&
        fvm_gc_pin(context, data.object) == FVM_OK;
}


bool valid_and_failure(FVM_Context *context, FVM_Context *foreign, FVM_Value &commands, FVM_Value &data)
{
    VectorValue *c = vector_value(context, commands);
    VectorValue *d = vector_value(context, data);
    if (!c || !d)
    {
        return false;
    }
    const double move[] = {2, 3}, invalid[] = {4, std::numeric_limits<double>::quiet_NaN()};
    const double wide[] = {std::numeric_limits<double>::quiet_NaN(), 999, 8, 9};
    const double cubic[] = {8, 12, 12, 12, 12, 8};
    if (fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_MOVE_TO, move, 2, 10) != FVM_OK ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_NO_OP, 0, 0, 10) != FVM_OK ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_WIDE_LINE_TO, wide, 4, 10) != FVM_OK)
    {
        return false;
    }

    /* EN: Invalid versions, types, ownership, operand count and coordinates.
     * RU: Ошибки версии, типа, владельца, числа операндов и координат. */
    if (fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_LINE_TO, invalid, 2, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_LINE_TO, move, 1, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            99, move, 2, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_MOVE_TO, move, 2, 9) != FVM_UNSUPPORTED ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_CUBIC_CURVE_TO, cubic, 6, 10) != FVM_UNSUPPORTED ||
        fvm_graphics_path_vector_append(context, data.object, commands.object,
            FVM_GRAPHICS_PATH_MOVE_TO, move, 2, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_path_vector_append(foreign, commands.object, data.object,
            FVM_GRAPHICS_PATH_MOVE_TO, move, 2, 10) != FVM_INVALID_ARGUMENT ||
        c->elements.size() != 3 || d->elements.size() != 6 ||
        c->elements[0].number != FVM_GRAPHICS_PATH_MOVE_TO || d->elements[0].number != 2)
    {
        return false;
    }

    /* EN: Fixed commands reject all additions; fixed data allows NO_OP.
     * RU: Fixed команды запрещают добавление; fixed данные допускают NO_OP. */
    c->fixed = true;
    if (fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_NO_OP, 0, 0, 10) != FVM_INVALID_ARGUMENT)
    {
        return false;
    }
    c->fixed = false;
    d->fixed = true;
    if (fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_LINE_TO, move, 2, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_NO_OP, 0, 0, 10) != FVM_OK ||
        c->elements.size() != 4 || d->elements.size() != 6)
    {
        return false;
    }
    d->fixed = false;
    if (fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_CUBIC_CURVE_TO, cubic, 6, 13) != FVM_OK ||
        fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }

    /* EN: Consume the exact retained data with the ordinary C path decoder.
     * RU: Использовать точные сохранённые данные обычным C декодером пути. */
    std::vector<long> selectors(c->elements.size());
    std::vector<double> operands(d->elements.size());
    for (size_t i = 0; i < selectors.size(); ++i)
    {
        selectors[i] = static_cast<long>(c->elements[i].number);
    }
    for (size_t i = 0; i < operands.size(); ++i)
    {
        operands[i] = d->elements[i].number;
    }
    FVM_Path *path = 0;
    FVM_PathCommand item;
    const bool ok = selectors.size() == 5 && operands.size() == 12 &&
        fvm_graphics_path_build(&selectors[0], selectors.size(), &operands[0], operands.size(),
            0, 0, 13, &path) == FVM_OK && fvm_path_count(path) == 3 &&
        fvm_path_get(path, 1, &item) == FVM_OK && item.verb == FVM_PATH_LINE &&
        item.x[0] == 8 && item.y[0] == 9 &&
        fvm_path_get(path, 2, &item) == FVM_OK && item.verb == FVM_PATH_CUBIC &&
        item.x[2] == 12 && item.y[2] == 8;
    fvm_path_destroy(path);
    if (!ok)
    {
        return false;
    }
    c->elements.resize(FVM_GRAPHICS_PATH_MAX_COMMANDS);
    return fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_NO_OP, 0, 0, 10) == FVM_OUT_OF_MEMORY &&
        c->elements.size() == FVM_GRAPHICS_PATH_MAX_COMMANDS && d->elements.size() == 12;
}


/* [GC:] EN: Exhaust shared work between the two precharges, not during publication.
 * RU: Исчерпать общий бюджет между двумя предварительными списаниями, не при публикации. */
bool bounded_work()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_Value commands, data;
    const double move[] = {1, 2};
    if (fvm_config_init(&config) != FVM_OK)
    {
        return false;
    }
    config.instruction_limit = 1;
    const bool ready = fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        vectors(context, commands, data);
    const bool ok = ready && fvm_graphics_path_vector_append(context, commands.object, data.object,
        FVM_GRAPHICS_PATH_MOVE_TO, move, 2, 10) == FVM_ERROR &&
        vector_value(context, commands)->elements.empty() &&
        vector_value(context, data)->elements.empty();
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return ok;
}

/* [GC:] EN: Exercise the C batch boundary without ABC and check actual retained
 * state, not just the error result. RU: Проверить C границу пакета без ABC,
 * сравнить реальное сохраняемое состояние, а не только код ошибки. */
bool drawing_batch(FVM_Context *context, FVM_Context *foreign)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *clip = 0, *data = 0, *paths = 0;
    FVM_Value list, other, fill, mesh, vertices, end;
    if (fvm_standard_install(context) != FVM_OK ||
        fvm_movieclip_create(context, "data", 1, &clip) != FVM_OK ||
        fvm_gc_pin(context, clip) != FVM_OK ||
        state(clip, data) != FVM_OK || private_object(data, "paths", paths) != FVM_OK ||
        new_vector(context, VectorGraphicsDataType, 0, false, list) != FVM_OK ||
        fvm_gc_pin(context, list.object) != FVM_OK ||
        new_vector(foreign, VectorGraphicsDataType, 0, false, other) != FVM_OK ||
        new_library_value(context, NativeGraphicsSolidFill, fill) != FVM_OK ||
        fvm_gc_pin(context, fill.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsTrianglePath, mesh) != FVM_OK ||
        fvm_gc_pin(context, mesh.object) != FVM_OK ||
        new_library_value(context, NativeGraphicsEndFill, end) != FVM_OK ||
        fvm_gc_pin(context, end.object) != FVM_OK ||
        new_vector(context, VectorNumberType, 6, false, vertices) != FVM_OK ||
        fvm_gc_pin(context, vertices.object) != FVM_OK)
    {
        return false;
    }
    const double xy[] = {0, 0, 40, 0, 0, 40};
    VectorValue *numbers = vector_value(context, vertices);
    for (size_t i = 0; i < 6; ++i)
    {
        numbers->elements.set(i, number(xy[i]));
    }
    fill.object->indexed[LibraryFirst] = number(0x224466);
    fill.object->indexed[LibrarySecond] = number(0.75);
    mesh.object->indexed[LibraryFirst] = vertices;
    FVM_Value culling;
    fvm_value_string(&culling, "none");
    mesh.object->indexed[LibraryFourth] = culling;

    VectorValue *records = vector_value(context, list);
    records->elements.push_back(fill);
    records->elements.push_back(mesh);
    records->elements.push_back(end);
    if (fvm_graphics_clip_draw_data(context, clip, list.object, 10) != FVM_OK ||
        fvm_graphics_clip_draw_data(context, clip, list.object, 9) != FVM_UNSUPPORTED ||
        fvm_graphics_clip_draw_data(context, clip, other.object, 10) != FVM_INVALID_ARGUMENT ||
        fvm_graphics_clip_draw_data(context, clip, vertices.object, 10) != FVM_INVALID_ARGUMENT ||
        paths->indexed.size() != 1)
    {
        return false;
    }
    FVM_Object *part = paths->indexed.begin()->second.object;
    FVM_Value rgb, alpha, active, original_pen;
    if (!part || field(part, "rgb", rgb) != FVM_OK || rgb.number != 0x224466 ||
        field(part, "alpha", alpha) != FVM_OK || alpha.number != 75 ||
        field(data, "fill", active) != FVM_OK || active.number != 0 ||
        field(data, "cx", original_pen) != FVM_OK)
    {
        return false;
    }

    /* EN: Modify the live record, draw it into scratch, then fail at the last
     * item. Earlier visible geometry and all current styles must survive.
     * RU: Изменить живую запись, нарисовать во временное состояние, затем
     * ошибиться на последней записи. Прежняя геометрия и стили сохраняются. */
    for (size_t i = 0; i < 6; i += 2)
    {
        numbers->elements.set(i, number(xy[i] + 60));
    }
    fill.object->indexed[LibraryFirst] = number(0xff0000);
    records->elements.set(2, object(0));
    if (fvm_graphics_clip_draw_data(context, clip, list.object, 10) != FVM_INVALID_ARGUMENT)
    {
        return false;
    }
    FVM_Object *same_data = 0, *same_paths = 0;
    FVM_Value same_pen, same_fill;
    int first = -1, second = -1;
    if (state(clip, same_data) != FVM_OK || same_data != data ||
        private_object(same_data, "paths", same_paths) != FVM_OK || same_paths != paths ||
        paths->indexed.size() != 1 || paths->indexed.begin()->second.object != part ||
        field(data, "cx", same_pen) != FVM_OK || same_pen.number != original_pen.number ||
        field(data, "fill", same_fill) != FVM_OK || same_fill.number != 0 ||
        fvm_gc_collect(context, 0) != FVM_OK ||
        fvm_scene3d_clip_hit_shape(context, clip, 5, 5, &first) != FVM_OK || first != 1 ||
        fvm_scene3d_clip_hit_shape(context, clip, 65, 5, &second) != FVM_OK || second != 0)
    {
        return false;
    }
    const unsigned long old_limit = context->runtime->config.instruction_limit;
    context->runtime->config.instruction_limit = 1;
    const FVM_Result budget = fvm_graphics_clip_draw_data(context, clip, list.object, 10);
    // EN: Exhaust work after the fill and mesh have both been staged.
    // RU: Исчерпать бюджет после подготовки и заливки, и mesh.
    context->runtime->config.instruction_limit =
        static_cast<unsigned long>(data->properties.size() + paths->indexed.size() + 8);
    const FVM_Result late_budget = fvm_graphics_clip_draw_data(context, clip, list.object, 10);
    context->runtime->config.instruction_limit = old_limit;
    FVM_Value final_fill;
    return budget == FVM_ERROR && late_budget == FVM_ERROR &&
        paths->indexed.size() == 1 && field(data, "fill", final_fill) == FVM_OK && final_fill.number == 0;
}

}


int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *foreign = 0;
    FVM_Value commands, data;
    const bool ready = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_context_create(runtime, &foreign) == FVM_OK &&
        vectors(context, commands, data);
    const bool result = ready && valid_and_failure(context, foreign, commands, data) && bounded_work() && drawing_batch(context, foreign);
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
        return 1;
    }
    std::puts("GraphicsPath vector append and GraphicsData batch: copy, fixed, version, limits, rollback, work, GC passed");
    return 0;
}
