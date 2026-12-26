/* Copyright (c) 2026 bhgv
 * EN: Prepare a live SWF path by calling the shared C ABI from a native host.
 * RU: Подготовить живой путь SWF общим C ABI из нативного хоста.
 */
#include "flashvm/graphics_path.h"
#include "flashvm/gc.h"
#include "../../../src/avm2/vector_value.hpp"
#include <cstdio>

namespace
{
using namespace fvm_avm2;

/* [GC:] EN: This internal example creates and roots AVM2 vector objects.
 * RU: Внутренний пример создаёт и удерживает корнями объекты векторов AVM2. */
bool demonstrate(FVM_Context *context)
{
    FVM_Value commands, data;
    if (new_vector(context, VectorIntType, 0, false, commands) != FVM_OK ||
        fvm_gc_pin(context, commands.object) != FVM_OK ||
        new_vector(context, VectorNumberType, 0, false, data) != FVM_OK ||
        fvm_gc_pin(context, data.object) != FVM_OK)
    {
        return false;
    }

    /* EN: Prepare two commands. The source operands remain caller-owned.
     * RU: Подготовить две команды. Исходные операнды принадлежат вызывающему. */
    const double move[] = {2, 3};
    double line[] = {12, 8};
    if (fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_MOVE_TO, move, 2, 10) != FVM_OK ||
        fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_LINE_TO, line, 2, 10) != FVM_OK)
    {
        return false;
    }
    line[0] = 999;
    if (fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }

    /* EN: A failed append leaves the previous command and data lists intact.
     * RU: Ошибочное добавление сохраняет прежние списки команд и данных. */
    if (fvm_graphics_path_vector_append(context, commands.object, data.object,
            FVM_GRAPHICS_PATH_CURVE_TO, line, 2, 10) != FVM_INVALID_ARGUMENT)
    {
        return false;
    }
    const VectorValue *c = vector_value(context, commands);
    const VectorValue *d = vector_value(context, data);
    if (!c || !d || c->elements.size() != 2 || d->elements.size() != 4)
    {
        return false;
    }
    long selectors[2];
    double coordinates[4];
    for (size_t i = 0; i < 2; ++i)
    {
        selectors[i] = static_cast<long>(c->elements[i].number);
    }
    for (size_t i = 0; i < 4; ++i)
    {
        coordinates[i] = d->elements[i].number;
    }

    /* EN: Decode the retained stream using exactly the ordinary path API.
     * RU: Декодировать сохранённый поток обычным API графического пути. */
    FVM_Path *path = 0;
    FVM_PathCommand item;
    const bool success = fvm_graphics_path_build(selectors, 2, coordinates, 4,
        0, 0, 10, &path) == FVM_OK && fvm_path_count(path) == 2 &&
        fvm_path_get(path, 1, &item) == FVM_OK && item.verb == FVM_PATH_LINE &&
        item.x[0] == 12 && item.y[0] == 8;
    if (success)
    {
        std::printf("commands %lu, coordinates %lu, endpoint %.0f %.0f\n",
            static_cast<unsigned long>(c->elements.size()),
            static_cast<unsigned long>(d->elements.size()), item.x[0], item.y[0]);
    }
    fvm_path_destroy(path);
    return success;
}
}

int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    const bool ready = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK;
    const bool result = ready && demonstrate(context);
    if (context)
    {
        fvm_context_destroy(context); /* EN/RU: Releases both roots. / Освобождает оба корня. */
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    return result ? 0 : 1;
}
