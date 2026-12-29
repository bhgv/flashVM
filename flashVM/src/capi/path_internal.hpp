/* Copyright (c) 2026 bhgv
 * EN: Inspect independently closed subpaths without making an owning copy.
 * RU: Запрашивать отдельные замкнутые подконтура без создания копии.
 */
#ifndef FVM_PATH_INTERNAL_HPP
#define FVM_PATH_INTERNAL_HPP /* Private geometry queries. */
#include "flashvm/path.h"


/* EN: Read exact bounds of [first, end). A nonempty range starts with Move.
 * RU: Прочитать точные границы [first, end). Непустой диапазон начинается с Move. */
FVM_Result fvm_path_bounds_range(const FVM_Path &path, size_t first, size_t end, FVM_PathBounds &out);


/* EN: Validate all six components against the native path coordinate representation.
 * RU: Сверить все шесть компонентов с представлением координат нативного контура. */
bool fvm_path_affine_valid(const FVM_Affine *matrix);


/* EN: Transform active coordinates with a validated affine. A null matrix is identity.
 * On failure the caller discards the partially transformed command.
 * RU: Преобразовать активные координаты проверенной матрицей. Null означает единичную.
 * При ошибке вызывающий отбрасывает частично преобразованную команду. */
bool fvm_path_transform_command(FVM_PathCommand &command, const FVM_Affine *matrix);
#endif
