/* Copyright (c) 2027 bhgv
 * EN: Shared normalized model storage for script arrays and trusted model exchange.
 * RU: Общая нормированная геометрия скриптовых массивов и обмена моделями.
 */
#ifndef FVM_BITMAP_PREVIEW_MODEL_HPP
#define FVM_BITMAP_PREVIEW_MODEL_HPP
#include "bitmap_state.hpp"


/* EN: Normalized XYZ kept in double precision until face construction.
 * RU: Нормированные XYZ в double до построения грани. */
struct FvmPreviewPoint
{
    double values[3]; /* XYZ in camera space units / XYZ в единицах камеры. */
};


/* EN: Build three expanded corners from validated point indices, a flat face
 * normal and RGB24. Borrow points/indices; write exactly three out elements.
 * RU: Построить три угла из проверенных индексов, плоской нормали и RGB24.
 * Заимствовать points/indices; записать ровно три элемента out. */
void fvm_preview_face(const FvmPreviewPoint *points, const size_t *indices,
    unsigned long rgb, FvmPreviewVertex *out);


/* [GC:] EN: Atomically replace one rooted bitmap's retained model on its
 * owner thread. Borrow owner/bitmap, exchange candidate vectors only after
 * allocating any useful projection cache. On allocation exception no change.
 * RU: Атомарно заменить сохранённую модель удерживаемого bitmap в потоке
 * owner. Обменять векторы кандидата лишь после выделения полезного кеша
 * проекций. При исключении выделения состояние неизменно. */
void fvm_preview_commit_model(FVM_Context &owner, FVM_BitmapState &bitmap,
    fvm_detail::vector<FvmPreviewVertex> &vertices,
    fvm_detail::vector<uint32_t> &corner_points, fvm_detail::vector<uint32_t> &first_corners);


/* EN: Validate links and replace point with the weighted result. False rejects the scratch point.
 * RU: Проверить связи и перенести point по весам. При отказе временную точку отбросить. */
bool fvm_skin_point(double *point, const double *links, unsigned long length,
    const fvm_detail::vector<SkinTransform> &palette);


/* EN: On the bitmap owner, build CPU corners and discard any pending GPU palette only
 * after validation. The palette may alias bitmap's own copy. Allocation can throw.
 * RU: В потоке владельца собрать углы CPU. Сбросить матрицы GPU лишь при успехе.
 * Допускается собственная палитра bitmap. Выделение памяти может вызвать исключение. */
bool fvm_materialize_skin(FVM_BitmapState *bitmap, const fvm_detail::vector<SkinTransform> &palette);
#endif
