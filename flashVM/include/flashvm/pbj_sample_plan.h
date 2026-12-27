/* Copyright (c) 2026 bhgv
 * EN: Optional textured extension of the shared finite PBJ execution plan.
 * RU: Необязательное текстурное расширение общего конечного плана PBJ.
 */
#ifndef FVM_PBJ_SAMPLE_PLAN_H
#define FVM_PBJ_SAMPLE_PLAN_H
#include "flashvm/pbj_grid.h"
#include "flashvm/pbj_texture.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Sample one declared texture by its wire index (0..255). Fill exactly
 * count finite declared channels or return an error, even for an RGBA write.
 * The callback may not mutate the
 * plan, input/output buffers, grid or the job executing it. No AS callbacks.
 * RU: Выборка объявленной текстуры по индексу формата (0..255). Заполнить
 * ровно count объявленных конечных каналов либо вернуть ошибку, даже при
 * записи RGBA. Вызов не меняет план,
 * входы/выходы, сетку и выполняющее её задание. Без вызовов AS.
 */
typedef FVM_Result (*FVM_PbjSampleFunction)(void *opaque, unsigned int image_index,
    FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count);


/* EN: Like the original plan constructor, plus texture declarations and
 * nearest/linear instructions writing the declared number of channels or a
 * full RGBA register, with deterministic zero padding in the CPU profile.
 * The original constructor remains texture-free.
 * RU: Как исходный конструктор, плюс объявления текстур и команды nearest/linear
 * с записью объявленного числа каналов либо всего RGBA-регистра с
 * детерминированным дополнением нулями в CPU-профиле. Исходный конструктор без текстур.
 */
FVM_API FVM_Result fvm_pbj_float_plan_create_sampled(const FVM_Pbj *source,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info);


/* EN: Return declared channels for one texture index, or zero if absent.
 * RU: Вернуть объявленное число каналов индекса текстуры или ноль. */
FVM_API unsigned int fvm_pbj_float_texture_channels(const FVM_PbjFloatPlan *plan,
    unsigned int image_index);


/* EN: As plan_run, with a required sampling callback for textured plans.
 * The original plan_run rejects textured plans without a callback.
 * RU: Как plan_run, с обязательной выборкой для текстурных планов.
 * Исходный plan_run отказывает текстурному плану без функции выборки. */
FVM_API FVM_Result fvm_pbj_float_plan_run_sampled(const FVM_PbjFloatPlan *plan,
    const float *input, size_t input_count, FVM_PbjSampleFunction sample,
    void *sample_opaque, float *output, size_t output_count);


/* EN: As grid_run, with sampling and separate work-poll state.
 * RU: Как grid_run, с выборкой и отдельным состоянием опроса бюджета. */
FVM_API FVM_Result fvm_pbj_float_grid_run_sampled(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const float *input, size_t input_count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed);

#ifdef __cplusplus
}
#endif
#endif
