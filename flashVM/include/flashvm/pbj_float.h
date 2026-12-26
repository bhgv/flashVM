/* Copyright (c) 2026 bhgv
 * EN: Backend-neutral finite float PBJ plan and single-pixel C90 executor.
 * RU: Независимый от backend план конечных float PBJ и исполнитель пикселя C90.
 */

#ifndef FVM_PBJ_FLOAT_H
#define FVM_PBJ_FLOAT_H

#include "flashvm/pbj.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PBJ_FLOAT_REGISTERS 256  /* EN: Maximum index space per bank; RU: пространство регистров каждого банка. */
#define FVM_PBJ_FLOAT_INPUTS 256     /* EN: Maximum flattened input cells; RU: предел входных ячеек. */
#define FVM_PBJ_FLOAT_OPERATIONS 4096 /* EN: Maximum plan instructions; RU: предел команд плана. */


/* EN: Owned immutable verified plan, independent of source directory lifetime.
 * RU: Неизменяемый проверенный план во владении, независимый от жизни каталога.
 */
typedef struct FVM_PbjFloatPlan FVM_PbjFloatPlan;


/* EN: Arity of the specific plan in float cells, not pixels.
 * RU: Арность конкретного плана в ячейках float, не в пикселях.
 */
typedef struct FVM_PbjFloatInfo {
    size_t input_count;     /* EN: Flattened declared inputs; RU: развёрнутые входы. */
    size_t output_count;    /* EN: One output declaration, 1–4 cells; RU: один выход, 1–4 ячейки. */
    size_t operation_count; /* EN: Decoded instruction count, all arms; RU: число команд всех ветвей. */
} FVM_PbjFloatInfo;


/* EN: Validate a version-1 finite float program, build owned plan and return
 * plan/arity via out/info only on success. source is borrowed during call.
 * Matrix inputs, typed temporaries and forward branches are supported; no textures.
 * RU: Проверить конечный float PBJ версии 1, построить собственный план,
 * выдать out/info только при успехе. source заимствован до возврата.
 * Допустимы матричные входы, типизированные временные и прямые переходы; нет текстур.
 */
FVM_API FVM_Result fvm_pbj_float_plan_create(const FVM_Pbj *source,
                                            FVM_PbjFloatPlan **out,
                                            FVM_PbjFloatInfo *info);


/* EN: Evaluate one finite float sample with a live immutable plan.
 * input_count/output_count must match info exactly; input may be NULL only
 * with zero cells. Inputs in declaration order, channels R/G/B/A order within
 * masks, matrices in column-major order. Output unchanged on errors, may overlap input. No shared scratch.
 * RU: Вычислить один конечный float-отсчёт по живому неизменяемому плану.
 * input_count/output_count точно равны info; input == NULL лишь при нуле.
 * Входы в порядке объявлений, каналы R/G/B/A внутри масок, матрицы по столбцам.
 * При ошибке выход не меняется, может пересекаться с входом. Нет общего буфера.
 */
FVM_API FVM_Result fvm_pbj_float_plan_run(const FVM_PbjFloatPlan *plan,
                                         const float *input, size_t input_count,
                                         float *output, size_t output_count);


/* EN: Release owned plan after all readers finish; NULL is accepted.
 * RU: Освободить собственный план после всех читателей; NULL допустим.
 */
FVM_API void fvm_pbj_float_plan_destroy(FVM_PbjFloatPlan *plan);

#ifdef __cplusplus
}
#endif

#endif
