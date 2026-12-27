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
#endif
