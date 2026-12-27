/* Copyright (c) 2026 bhgv
 * EN: Owner-local retained CPU shader styles for native Graphics.
 * RU: Удерживаемые CPU-стили шейдеров Graphics в потоке владельца.
 */
#ifndef FLASHVM_GRAPHICS_SHADER_H
#define FLASHVM_GRAPHICS_SHADER_H
#include "flashvm/path.h"

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Set the fill (stroke=0) or active line paint (stroke=1) of a same-owner
 * native clip, SWF 10+. Borrow a non-null native Shader and optional affine
 * shader-to-local Matrix (null means identity). Snapshot the shader's program,
 * uniforms, binding identities and matrix before changing the pen; live
 * image contents are sampled during rendering. Inactive line remains inactive.
 * Only finite RGB/RGBA CPU plans are admitted. Failure preserves the pen.
 * Owner thread only; no script callback. Draw with existing Graphics calls.
 * RU: Установить заливку (stroke=0) либо активную обводку (stroke=1) нативного
 * клипа того же владельца, SWF 10+. Заимствовать непустой Shader и необязательную
 * аффинную матрицу шейдер→локальные координаты (null — единичная).
 * Снять программу, параметры, привязки и матрицу до изменения пера;
 * содержимое живых изображений считывается при рисовании. Неактивная линия
 * остаётся неактивной. Допускаются конечные CPU RGB/RGBA-планы.
 * При ошибке перо неизменно. Только поток владельца; без вызова скрипта.
 */
FVM_API FVM_Result fvm_graphics_clip_shader_fill(FVM_Context *context, FVM_Object *clip,
    FVM_Object *shader, const FVM_Affine *matrix, int stroke, unsigned int swf_version);

#ifdef __cplusplus
}
#endif
#endif
