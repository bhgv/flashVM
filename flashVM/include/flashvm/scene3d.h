/* Copyright (c) 2026 bhgv
 * EN: Expose context-free spatial matrix, perspective and plane picking operations.
 * RU: Предоставить независимые от контекста пространственные матрицы, проекцию и выбор плоскости.
 */
#ifndef FLASHVM_SCENE3D_H
#define FLASHVM_SCENE3D_H
#include "flashvm/affine.h"

/* EN: Number of binary32 entries in a column-major homogeneous matrix.
 * RU: Количество коэффициентов binary32 однородной матрицы по столбцам. */
#define FVM_SCENE3D_MATRIX_ELEMENTS 16

#ifdef __cplusplus
extern "C"
{
#endif


/* EN: Homogeneous transform, four successive columns, translation at indices 12,13,14.
 * RU: Однородное преобразование, четыре столбца подряд, перенос в индексах 12,13,14. */
typedef struct FVM_Scene3DMatrix
{
    float values[FVM_SCENE3D_MATRIX_ELEMENTS]; /* EN: Coefficients. / RU: Коэффициенты. */
} FVM_Scene3DMatrix;


/* EN: Camera coordinates in Stage pixels; the eye lies at (x,y,-focal).
 * RU: Координаты камеры в пикселях сцены; глаз находится в (x,y,-focal). */
typedef struct FVM_Scene3DCamera
{
    double x;     /* EN: Horizontal center. / RU: Горизонтальный центр. */
    double y;     /* EN: Vertical center. / RU: Вертикальный центр. */
    double focal; /* EN: Positive distance in pixels. / RU: Положительное расстояние в пикселях. */
} FVM_Scene3DCamera;


/* EN: Convert a finite 2D affine matrix to a finite homogeneous binary32 transform.
 * Return INVALID_ARGUMENT on invalid pointers or overflow; preserve out on failure.
 * No context, allocation or callback. Caller owns both objects.
 * RU: Преобразовать конечную матрицу 2D в конечную однородную матрицу binary32.
 * INVALID_ARGUMENT при неверном указателе или переполнении; при отказе out неизменен.
 * Контекст, выделение и callback не нужны. Объекты принадлежат вызывающему. */
FVM_API FVM_Result fvm_scene3d_from_affine(const FVM_Affine *affine, FVM_Scene3DMatrix *out);


/* EN: Compose parent times local, verifying finite coefficients. Inputs and out may alias.
 * INVALID_ARGUMENT preserves out. Caller owns all storage; no context, allocation or GC.
 * RU: Вычислить parent * local с проверкой конечности. Допустимо совпадение входов и out.
 * При INVALID_ARGUMENT out прежний. Память вызывающего; нет контекста, выделения или GC. */
FVM_API FVM_Result fvm_scene3d_compose(const FVM_Scene3DMatrix *parent, const FVM_Scene3DMatrix *local,
                                       FVM_Scene3DMatrix *out);


/* EN: Map source-local coordinates into target-local coordinates through their common world.
 * A singular target, invalid pointer or nonfinite coefficient returns INVALID_ARGUMENT.
 * Inputs and out can alias. Error preserves out. Context-free, allocation-free and GC-free.
 * RU: Перевести локальные координаты source в локальные target через общий мир.
 * Вырожденная цель, неверный указатель или бесконечность дают INVALID_ARGUMENT.
 * Допустимо совпадение входов и out. Ошибка сохраняет out. Без контекста, выделения и GC. */
FVM_API FVM_Result fvm_scene3d_relative(const FVM_Scene3DMatrix *source, const FVM_Scene3DMatrix *target,
                                        FVM_Scene3DMatrix *out);


/* EN: Project a local point through world and camera into distinct Stage pixel outputs.
 * Points at/behind the eye, nonfinite results and invalid pointers cause INVALID_ARGUMENT.
 * Both outputs are unchanged on error and may alias the input camera's fields.
 * Context-free and nonblocking. Does not perform clipping against stage edges.
 * RU: Спроецировать локальную точку через world и camera в разные выходные пиксели сцены.
 * Точки в глазу/за ним, нечисловые результаты и неверные указатели дают INVALID_ARGUMENT.
 * Ошибка сохраняет оба выхода; допустимо совпадение с полями камеры.
 * Без контекста и блокировки. Отсечение по краям сцены не выполняется. */
FVM_API FVM_Result fvm_scene3d_project(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                       double x, double y, double z, double *out_x, double *out_y);


/* EN: Intersect a Stage ray with the transformed local plane z=0. Return local pixel x,y.
 * Invalid parameters, a collapsed plane or a hidden intersection return INVALID_ARGUMENT.
 * Distinct outputs are unchanged on failure and may alias camera fields.
 * Caller owns storage. No allocation, callback, context or GC.
 * RU: Пересечь луч сцены с преобразованной локальной плоскостью z=0. Вернуть x,y в пикселях.
 * Ошибки параметров, вырождение и скрытое пересечение дают INVALID_ARGUMENT.
 * Разные выходы неизменны при отказе и могут совпадать с полями камеры.
 * Память вызывающего. Нет выделения, callback, контекста или GC. */
FVM_API FVM_Result fvm_scene3d_unproject(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                         double x, double y, double *out_x, double *out_y);
#ifdef __cplusplus
}
#endif
#endif
