/* Copyright (c) 2026 bhgv
 * EN: Send detached local paints to the retained host layer builder.
 * RU: Передать независимые локальные команды сборщику слоёв хоста.
 */
#ifndef FVM_MOVIE_LAYER_CAPTURE_HPP
#define FVM_MOVIE_LAYER_CAPTURE_HPP
#include "flashvm/host_layers.h"
#include "movie_raster.h"
#include "../details/vector.hpp"

#define FVM_HOST_LAYER_MAX_EXTENT 4096U        /* Maximum dimension of one local plane. */
#define FVM_HOST_LAYERS_BYTES (32U * 1024U * 1024U) /* Maximum pixel bytes in one committed frame. */

/* EN: Borrow one detached recording and its current composition parameters.
 * RU: Заимствовать независимую запись и её параметры композиции. */
typedef FVM_Result (*FVM_MovieLayerSink)(const FVM_MovieRaster &, const FVM_HostLayer &, void *);


/* [GC:] EN: Read the marked direct children of root in painter order. Keep VM
 * objects under the owner barrier and pass only detached inputs to sink.
 * RU: Обойти отмеченных детей root в порядке рисования. Защитить объекты
 * барьером владельца, передать sink только независимые входные данные. */
FVM_Result fvm_movie_layers_capture(FVM_Context *context, FVM_Object *root, FVM_MovieLayerSink sink, void *userdata);


/* EN: Compare exact paint inputs for a supported local recording. Reject unsafe
 * composition or artwork extending past the declared rectangle.
 * RU: Сравнить точные данные поддерживаемой локальной записи. Отклонить сложную
 * композицию и рисунок, выходящий за указанный прямоугольник. */
FVM_Result fvm_movie_layer_key(const FVM_MovieRaster &job, fvm_detail::vector<unsigned char> &bytes);
#endif
