/* Copyright (c) 2026 bhgv
 * EN: Native context-local reuse of immutable bitmap layers.
 * RU: Переиспользование неизменяемых растровых слоёв в пределах контекста.
 */
#ifndef FVM_MOVIE_RASTER_CACHE_HPP
#define FVM_MOVIE_RASTER_CACHE_HPP /* Guard detached cache ownership and lookup. */
#include "../details/vector.hpp"

#define FVM_BITMAP_CACHE_KEY_BYTES (256U * 1024U)   /* Maximum copied replay inputs per eligible layer. */
#define FVM_BITMAP_CACHE_PIXEL_BYTES (1024U * 1024U) /* Maximum packed RGBA storage of an eligible layer. */

struct FVM_RasterCache;
class RasterPlane;


/* EN: Create one optional cache, with a larger entry limit for text rows.
 * RU: Создать необязательный кэш с увеличенным числом записей для строк текста. */
FVM_RasterCache *fvm_raster_cache_create(unsigned long memory_limit, bool text_rows = false);


/* EN: Retain an owned cache for a detached recording. / RU: Удержать кэш для независимой записи. */
void fvm_raster_cache_retain(FVM_RasterCache *cache);


/* EN: Release one reference on either thread. / RU: Освободить ссылку в любом потоке. */
void fvm_raster_cache_release(FVM_RasterCache *cache);


/* EN: Retain pixels matching all replay inputs, leaving plane unchanged on a miss.
 * RU: Удержать пиксели с совпавшими параметрами отрисовки или оставить plane при промахе. */
bool fvm_raster_cache_find(FVM_RasterCache *cache, const fvm_detail::vector<unsigned char> &key, RasterPlane &plane);


/* EN: Check whether packed pixels alone can fit inside the cache's immutable budget.
 * RU: Проверить, помещается ли упакованный растр в неизменный бюджет кэша. */
bool fvm_raster_cache_fits(const FVM_RasterCache *cache, unsigned width, unsigned height);


/* EN: Publish complete immutable pixels, taking the key only if admission succeeds.
 * RU: Опубликовать готовые неизменяемые пиксели, приняв ключ лишь при успешном добавлении. */
void fvm_raster_cache_store(FVM_RasterCache *cache, fvm_detail::vector<unsigned char> &key, const RasterPlane &plane);


/* EN: Observe the number of skipped rasterizations in a retained cache.
 * RU: Прочитать число пропущенных растеризаций в удерживаемом кэше. */
unsigned long fvm_raster_cache_hits(FVM_RasterCache *cache);
#endif
