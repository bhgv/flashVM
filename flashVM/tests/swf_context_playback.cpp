/* Copyright (c) 2026 bhgv
 * EN: Drive an actual two-frame SWF from the context clock and verify root lifetime.
 * RU: Продвижение настоящего двухкадрового SWF часами контекста и проверка корня.
 */
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <limits>


/* EN: Exit with the first failed condition and its purpose.
 * RU: Выйти при первом нарушении и напечатать, что проверялось. */
static void check(bool passed, const char *phase)
{
    if (!passed)
    {
        std::fprintf(stderr, "context playback: %s\n", phase);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Compare the property set by the current frame action on the root.
 * RU: Проверить значение свойства корня, заданное действием текущего кадра. */
static bool frame_value(FVM_Context *context, FVM_Object *root, double expected)
{
    FVM_Value value;
    return fvm_object_get(context, root, "step", &value) == FVM_OK &&
        value.type == FVM_VALUE_NUMBER && value.number == expected;
}


/* EN: Check both independently scheduled ticks and stable ownership across GC and reload.
 * RU: Проверить независимые такты и владение корнем через GC и замену фильма. */
static void check_movie(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    unsigned char movie[] = {
        'F', 'W', 'S', 8, 0, 0, 0, 0, 8, 0, 0x80, 12, 2, 0,
        0x1d, 3, 0x96, 6, 0, 0, 't', 'h', 'i', 's', 0, 0x1c,
        0x96, 6, 0, 0, 's', 't', 'e', 'p', 0, 0x96, 5, 0, 7, 1, 0, 0, 0, 0x4f, 0,
        0x40, 0,
        0x1d, 3, 0x96, 6, 0, 0, 't', 'h', 'i', 's', 0, 0x1c,
        0x96, 6, 0, 0, 's', 't', 'e', 'p', 0, 0x96, 5, 0, 7, 2, 0, 0, 0, 0x4f, 0,
        0x40, 0, 0, 0};
    movie[4] = sizeof(movie);

    FVM_Context *context = 0;
    FVM_Object *root = 0;
    check(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK, "create playable context");
    check(fvm_swf_root(context, &root) == FVM_UNSUPPORTED && !root &&
        fvm_advance(context, 1) == FVM_UNSUPPORTED, "require loaded movie bytes");
    check(fvm_load_memory(context, movie, sizeof(movie)) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        root, "prepare root without executing script");
    FVM_Value value;
    check(fvm_object_get(context, root, "step", &value) == FVM_OK && value.type == FVM_VALUE_UNDEFINED &&
        fvm_advance(context, 79) == FVM_OK &&
        fvm_object_get(context, root, "step", &value) == FVM_OK && value.type == FVM_VALUE_UNDEFINED,
        "carry fractional credit at the authored 12.5 fps");
    check(fvm_advance(context, 1) == FVM_OK && frame_value(context, root, 1), "enter the first frame");
    check(fvm_gc_collect(context, 0) == FVM_OK && root && fvm_advance(context, 79) == FVM_OK &&
        fvm_load_memory(context, movie, sizeof(movie) - 1) != FVM_OK && root &&
        fvm_advance(context, 1) == FVM_OK && frame_value(context, root, 2), "keep the root and credit after failed reload");
    check(fvm_advance(context, DBL_MAX) == FVM_INVALID_ARGUMENT && fvm_advance(context, -1) == FVM_INVALID_ARGUMENT &&
        fvm_advance(context, std::numeric_limits<double>::quiet_NaN()) == FVM_INVALID_ARGUMENT &&
        frame_value(context, root, 2), "reject invalid and excessive elapsed budgets");
    check(fvm_advance(context, 159) == FVM_OK && frame_value(context, root, 1) &&
        fvm_advance(context, 1) == FVM_OK && frame_value(context, root, 2), "wrap and retain fractional time");

    movie[10] = movie[11] = 0;
    FVM_Object *replacement = 0;
    check(fvm_advance(context, 50) == FVM_OK && fvm_load_memory(context, movie, sizeof(movie)) == FVM_OK &&
        fvm_swf_root(context, &replacement) == FVM_OK && root != replacement,
        "successfully replace the loaded root and reset the clock");
    check(fvm_advance(context, 80) == FVM_OK &&
        fvm_object_get(context, replacement, "step", &value) == FVM_OK && value.type == FVM_VALUE_UNDEFINED &&
        fvm_advance(context, 4) == FVM_OK && frame_value(context, replacement, 1), "use 12 fps for a zero header rate");
    fvm_context_destroy(context);
}


/* EN: Run the same movie under the portable and supported native engines.
 * RU: Запустить один фильм переносимым и поддерживаемым машинным движком. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    check(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "create runtime");
    check_movie(runtime, FVM_EXECUTION_INTERPRETER);
#ifdef JIT
    check_movie(runtime, FVM_EXECUTION_JIT);
#endif
    fvm_runtime_destroy(runtime);
    return 0;
}
