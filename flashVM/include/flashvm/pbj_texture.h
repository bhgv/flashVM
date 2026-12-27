/* Copyright (c) 2026 bhgv
 * EN: Backend-neutral finite float texture sampling for PBJ.
 * RU: Независимая от backend выборка конечных float-текстур PBJ.
 */
#ifndef FVM_PBJ_TEXTURE_H
#define FVM_PBJ_TEXTURE_H
#include "flashvm/pbj_float.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PBJ_TEXTURE_MAX_EXTENT 8388608UL /* EN: Half-pixel float precision; RU: точность полупикселя float. */

typedef enum FVM_PbjTextureFilter {
    FVM_PBJ_TEXTURE_NEAREST = 0, /* EN: Nearest pixel; RU: ближайший пиксель. */
    FVM_PBJ_TEXTURE_LINEAR = 1   /* EN: Four-tap interpolation; RU: интерполяция четырёх отсчётов. */
} FVM_PbjTextureFilter;

typedef enum FVM_PbjTextureBorder {
    FVM_PBJ_TEXTURE_CLAMP = 0, /* EN: Extend edge pixels; RU: продолжить крайние пиксели. */
    FVM_PBJ_TEXTURE_ZERO = 1   /* EN: Outside center returns zero; RU: внешний центр даёт ноль. */
} FVM_PbjTextureBorder;


/* EN: Borrow immutable packed row-major cells with 1–4 channels per pixel.
 * RU: Заимствовать неизменяемые упакованные ячейки по строкам, 1–4 на пиксель.
 */
typedef struct FVM_PbjTextureView {
    const float *cells;     /* EN: Borrowed pixels; RU: заимствованные пиксели. */
    size_t cell_count;       /* EN: Exact cell count; RU: точное число ячеек. */
    size_t width;            /* EN: Pixel columns; RU: столбцы пикселей. */
    size_t height;           /* EN: Pixel rows; RU: строки пикселей. */
    unsigned int channels;   /* EN: Cells per pixel; RU: ячеек на пиксель. */
} FVM_PbjTextureView;


/* EN: Sample at pixel-space (x,y), where the first pixel center is (0.5,0.5).
 * NEAREST uses floor; LINEAR interpolates relative to pixel centers. CLAMP
 * extends edge taps; ZERO returns zero for a center outside [0,width) ×
 * [0,height), and clamps taps otherwise. Require exact texture and result
 * cell counts and positive dimensions <= MAX_EXTENT. Unmodified result on
 * invalid shape, nonfinite coordinate or fetched cell. No hidden allocation.
 * Result may overlap texture cells; callers synchronize texture lifetimes.
 * RU: Выборка в пиксельных координатах (x,y), первый центр (0.5,0.5).
 * NEAREST использует floor; LINEAR интерполирует относительно центров.
 * CLAMP продолжает крайние отсчёты, ZERO даёт ноль для центра за пределами
 * [0,width) × [0,height), иначе ограничивает отсчёты краем. Требуются точные
 * количества ячеек и положительные размеры <= MAX_EXTENT. При неверной
 * форме, неконечных координатах или прочитанной ячейке результат неизменен.
 * Без скрытого выделения. Выход может пересекать ячейки; время жизни
 * текстуры синхронизирует вызывающий.
 */
FVM_API FVM_Result fvm_pbj_texture_sample(const FVM_PbjTextureView *view,
    float x, float y, FVM_PbjTextureFilter filter, FVM_PbjTextureBorder border,
    float *result, size_t result_count);

#ifdef __cplusplus
}
#endif
#endif
