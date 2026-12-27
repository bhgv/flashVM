/* Copyright (c) 2026 bhgv
 * EN: Exact numeric inputs for the existing finite PBJ plan and grid.
 * RU: Точные числовые входы существующего конечного плана и сетки PBJ.
 */
#ifndef FVM_PBJ_NUMBER_PLAN_H
#define FVM_PBJ_NUMBER_PLAN_H
#include "flashvm/pbj_sample_plan.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Create the same immutable plan with finite float and signed32 int/bool
 * inputs. A nonzero sampled admits textures. Output is still float/vector.
 * Input values follow wire declaration and lane order. Use the existing
 * float_plan_destroy to release the plan; both outputs unchanged on error.
 * RU: Создать тот же неизменяемый план с конечными float и signed32 int/bool
 * входами. Ненулевое sampled разрешает текстуры. Выход — float/вектор.
 * Значения в порядке объявлений и каналов формата. Освобождать существующим
 * float_plan_destroy; оба выхода неизменны при ошибке.
 */
FVM_API FVM_Result fvm_pbj_number_plan_create(const FVM_Pbj *source, int sampled,
    FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info);


/* EN: Double represents every signed32 exactly. Int/bool cells must be exact
 * integers in signed32 range; bool retains the raw integer. Float cells must
 * be finite and fit binary32, then round to float. No output before success.
 * Same callback contract as float_plan_run_sampled. Legacy float runners
 * reject plans with integer inputs rather than losing precision.
 * RU: Double точно представляет любой signed32. Ячейки int/bool требуют
 * целого в диапазоне signed32; bool сохраняет сырое целое. Float-ячейки
 * конечны, в диапазоне binary32, затем округляются во float. До успеха
 * выход неизменен. Контракт выборки как у float_plan_run_sampled.
 * Старые float-исполнители отвергают целые входы без потери точности.
 */
FVM_API FVM_Result fvm_pbj_number_plan_run(const FVM_PbjFloatPlan *plan,
    const double *input, size_t input_count, FVM_PbjSampleFunction sample,
    void *sample_opaque, float *output, size_t output_count);


/* EN: Same grid transaction boundaries as float_grid_run_sampled. Coordinates
 * replace only two float-bank cells. All inputs are snapshotted before polling.
 * RU: Те же границы записи сетки, что у float_grid_run_sampled. Координаты
 * заменяют только две ячейки float-банка. Входы копируются до опроса.
 */
FVM_API FVM_Result fvm_pbj_number_grid_run(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const double *input, size_t input_count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed);


/* EN: Run exactly count samples starting at zero-based absolute first index
 * in the same full grid/output array; count may be zero. first <= total and
 * count <= total-first. No allocation; inputs are snapshotted for each call.
 * Poll receives absolute indices and full total; completed receives the next
 * absolute index (unchanged on invalid admission). Other cells untouched.
 * Keep borrowed plan, grid, input and texture snapshot stable across calls
 * for a single logical job; publish staging only after the whole job succeeds.
 * RU: Исполнить ровно count отсчётов с абсолютного индекса first с нуля
 * в той же полной сетке/массиве выхода; count может быть нулём. first <= total,
 * count <= total-first. Без выделения; вход копируется при каждом вызове.
 * Опрос получает абсолютные индексы и полный total; completed — следующий
 * абсолютный индекс (не меняется при ошибке допуска). Другие ячейки неизменны.
 * Сохранять план, сетку, вход и снимок текстур между вызовами одного задания;
 * публиковать промежуточный буфер только после успеха всего задания.
 */
FVM_API FVM_Result fvm_pbj_number_grid_run_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, const double *input, size_t input_count,
    size_t first, size_t count, FVM_PbjSampleFunction sample, void *sample_opaque,
    float *output, size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque,
    size_t *completed);


/* EN: Affine variant of number_grid_run_range. X additionally increments
 * by x_per_row each row; Y increments by y_per_column each column. The base grid
 * is unchanged and the two terms may be zero. Coordinates are evaluated
 * at absolute indices with the same finite binary32 and rollback rules.
 * RU: Аффинный вариант number_grid_run_range. X дополнительно меняется
 * на x_per_row на каждой строке; Y — на y_per_column на каждом столбце.
 * Базовая сетка не меняется, оба члена могут быть нулём. Координаты
 * вычисляются по абсолютным индексам с прежними правилами binary32
 * и сохранением незавершённых отсчётов.
 */
FVM_API FVM_Result fvm_pbj_number_grid_run_affine_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, double x_per_row, double y_per_column,
    const double *input, size_t input_count, size_t first, size_t count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed);


/* EN: Map an absolute column/row to shader coordinates. Return FVM_NOT_FOUND
 * for a hidden sample: no PBJ instructions run and the output/mask are zero.
 * Other failures stop at that sample; OK supplies both finite coordinates
 * when coordinate inputs are used. Called even for a uniform-only grid.
 * RU: Отобразить абсолютный столбец/строку в координаты шейдера.
 * FVM_NOT_FOUND — скрытый отсчёт: PBJ не исполняется, выход и маска нулевые.
 * Иной отказ останавливает отсчёт; OK передаёт обе конечные координаты
 * при наличии координатных входов. Вызов даже без координатных входов.
 */
typedef FVM_Result (*FVM_PbjGridCoordinateMap)(void *opaque, size_t column,
    size_t row, double *x, double *y);


/* EN: Execute one absolute range using a required coordinate mapper instead
 * of affine coefficients. valid is a separate full-grid byte array of exact
 * width*height size, written with 1 on normal samples and 0 on hidden ones.
 * Mapping occurs after poll. Both mask and output preserve other intervals
 * and the failed sample; completed advances over hidden samples too.
 * No allocation; borrowed callback/state must remain stable and cannot
 * mutate plan/grid/buffers. All other parameters follow number_grid_run_range.
 * RU: Исполнить абсолютный диапазон с обязательным отображением координат
 * вместо аффинных коэффициентов. valid — отдельная полная байтовая маска
 * ровно width*height, 1 при обычном отсчёте, 0 при скрытом.
 * Отображение после poll. Маска/выход сохраняют остальные интервалы и
 * неудачный отсчёт; completed проходит и скрытые отсчёты.
 * Без аллокаций; заимствованные callback/состояние стабильны и не меняют
 * plan/grid/буферы. Остальные параметры как в number_grid_run_range.
 */
FVM_API FVM_Result fvm_pbj_number_grid_run_mapped_range(const FVM_PbjFloatPlan *plan,
    const FVM_PbjFloatGrid *grid, FVM_PbjGridCoordinateMap map, void *map_opaque,
    const double *input, size_t input_count, size_t first, size_t count,
    FVM_PbjSampleFunction sample, void *sample_opaque, float *output,
    size_t output_count, unsigned char *valid, size_t valid_count,
    FVM_PbjGridPoll poll, void *poll_opaque, size_t *completed);


#define FVM_PBJ_NUMBER_SAMPLED 1U     /* EN: Admit textures; RU: допустить текстуры. */
#define FVM_PBJ_NUMBER_ZERO_OUTPUT 2U /* EN: Initialize selected result only; RU: обнулить только выбранный выход. */


/* EN: Create a numeric plan with explicit profile flags. SAMPLED admits
 * textures. ZERO_OUTPUT initializes the last declared output to binary32
 * zero at each sample before executing instructions. Other uninitialized
 * cells still fail validation. Unknown flags are INVALID_ARGUMENT.
 * Same ownership and failure contract as number_plan_create.
 * RU: Создать числовой план с явными флагами профиля. SAMPLED допускает
 * текстуры. ZERO_OUTPUT инициализирует последний объявленный выход нулём
 * binary32 на каждом отсчёте до исполнения команд. Другие
 * неинициализированные ячейки всё ещё отклоняются. Неизвестные флаги —
 * INVALID_ARGUMENT. Владение и ошибки как у number_plan_create.
 */
FVM_API FVM_Result fvm_pbj_number_plan_create_profile(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info);


/* EN: Identical numeric profile, with optional polls before each compiled
 * record and each visited operation in the padding analysis. A refusal
 * releases the candidate and returns its exact code, leaving out/info intact.
 * No poll around bounded allocation, register bookkeeping or destruction.
 * RU: Тот же числовой профиль с необязательным опросом перед каждой записью
 * компиляции и каждой посещённой командой анализа дополнения. При отказе
 * уничтожить план, вернуть точный код, оставить out/info неизменными.
 * Ограниченные выделения, учёт регистров и освобождение не опрашиваются. */
FVM_API FVM_Result fvm_pbj_number_plan_create_profile_poll(const FVM_Pbj *source,
    unsigned int flags, FVM_PbjFloatPlan **out, FVM_PbjFloatInfo *info,
    FVM_PbjPreparePoll poll, void *opaque);

#ifdef __cplusplus
}
#endif
#endif
