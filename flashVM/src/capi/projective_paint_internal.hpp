/* Copyright (c) 2026 bhgv
 * EN: Common inverse map validation and sampling for path rasterizers.
 * RU: Общая проверка и выборка обратной карты для растеризаторов контуров.
 */
#ifndef FVM_PROJECTIVE_PAINT_INTERNAL_HPP
#define FVM_PROJECTIVE_PAINT_INTERNAL_HPP
#include "flashvm/projective_paint.h"

/* EN: Validate a copied map once at paint admission. / RU: Проверить карту один раз перед выборкой. */
bool fvm_projective_paint_map_valid(const FVM_ProjectivePaintMap &map);

/* EN: Sample prepared map into local coordinates; false means transparent.
 * RU: Выборка подготовленной карты в локальные координаты; false — прозрачность. */
bool fvm_projective_paint_local(const FVM_ProjectivePaintMap &map,
    double x, double y, double &local_x, double &local_y);
#endif
