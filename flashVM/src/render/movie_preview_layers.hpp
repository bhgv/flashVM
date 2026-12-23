/* Copyright (c) 2026 bhgv
 * EN: Internal retained vector layers for the isolated interactive movie preview.
 * RU: Внутренние кэшируемые векторные слои изолированного предпросмотра.
 */
#ifndef FVM_MOVIE_PREVIEW_LAYERS_HPP
#define FVM_MOVIE_PREVIEW_LAYERS_HPP
#include "movie_raster.h"

struct FVM_PreviewLayers; /* Owner-local cache of detached geometry keys and immutable pixels. */
class RasterPlane; /* Owned immutable raster storage after capture. */


/* EN: Allocate an optional owner-local cache under the runtime memory limit.
 * RU: Создать необязательный кэш владельца в пределах лимита памяти рантайма. */
FVM_PreviewLayers *fvm_preview_layers_create(unsigned long memory_limit);


/* EN: Release the owner's cache. A null cache is allowed.
 * RU: Освободить кэш владельца. Допускается null. */
void fvm_preview_layers_destroy(FVM_PreviewLayers *cache);


/* EN: Mark one presentation on the owner thread; now is monotonic milliseconds.
 * RU: Отметить один кадр в потоке владельца. Now задан в монотонных миллисекундах. */
void fvm_preview_layers_begin(FVM_PreviewLayers &cache, double now);


/* EN: Record local paint only on a cache miss. Data is borrowed during the call.
 * RU: Записать локальные контуры при промахе кэша. Data заимствуется на время вызова. */
typedef FVM_Result (*FVM_PreviewCapture)(FVM_MovieRaster &local, void *data);


/* EN: Composite one layer. The key identifies unchanged paints, color and quality.
 * RU: Наложить слой. Ключ определяет неизменные контуры, цвет и качество. */
FVM_Result fvm_preview_layer_draw(FVM_PreviewLayers &cache, unsigned long id, const void *key, size_t key_size,
    FVM_PreviewCapture capture, void *data, const FVM_Affine &world, FVM_RasterSurface &target);


/* EN: Bake the recorded solid paths at the supplied basis into a transparent tile. Return its origin.
 * RU: Запечь записанные контуры с заданным базисом в прозрачную плитку. Вернуть её начало. */
FVM_Result fvm_preview_layer_bake(const FVM_MovieRaster &local, const FVM_Affine &basis,
    size_t pixel_limit, RasterPlane &plane, int &left, int &top);


/* EN: Observe owner-local bake and reuse counts without exposing VM data.
 * RU: Прочитать счётчики растеризации и повторного использования без доступа к VM. */
void fvm_preview_layer_counts(const FVM_PreviewLayers &cache, unsigned long &bakes, unsigned long &reuses);

#endif
