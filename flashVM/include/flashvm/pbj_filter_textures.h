/* Copyright (c) 2026 bhgv
 * EN: Borrow detached secondary texture bindings for a PBJ layer.
 * RU: Заимствовать независимые привязки вторичных текстур слоя PBJ.
 */
#ifndef FVM_PBJ_FILTER_TEXTURES_H
#define FVM_PBJ_FILTER_TEXTURES_H
#include "flashvm/pbj_filter_render.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_PBJ_TEXTURE_INDICES 256U /* EN: Wire index space. / RU: Пространство индексов формата. */


/* EN: Bind one additional packed source to its explicit wire texture index.
 * RU: Привязать дополнительный упакованный источник к индексу формата. */
typedef struct FVM_PbjFilterTextureBinding {
    unsigned int index;       /* EN: Wire texture index, 0..255. / RU: Индекс формата, 0..255. */
    FVM_PbjTextureView view;   /* EN: Borrowed packed cells. / RU: Заимствованные ячейки. */
} FVM_PbjFilterTextureBinding;


/* EN: Initialized borrowed lookup; neither the table nor its views own pixels.
 * RU: Инициализированная заимствованная карта; таблица и виды не владеют пикселями. */
typedef struct FVM_PbjFilterTextureSet {
    const FVM_PbjTextureView *views[FVM_PBJ_TEXTURE_INDICES]; /* EN: Null means absent. / RU: Null — нет. */
} FVM_PbjFilterTextureSet;


/* EN: Initialize out, checking primary is a declared RGBA texture and
 * bindings cover every other declared index exactly once with correct shape
 * and channels. Entries may be in any order. count=0 permits NULL bindings.
 * Does not read cells or allocate; out unchanged on failure. After success
 * the caller keeps the array, views and their cells alive and immutable
 * throughout all samples. Primary index is absent from the returned table.
 * RU: Инициализировать out, проверив объявление RGBA primary и точное покрытие
 * остальных индексов привязками правильной формы и каналов. Любой порядок.
 * При count=0 допустим NULL. Не читает ячейки и не выделяет память, при отказе
 * out неизменен. После успеха вызывающий удерживает массив, виды и их ячейки
 * неизменными во время выборки. Основной индекс отсутствует в таблице. */
FVM_API FVM_Result fvm_pbj_filter_texture_set_init(const FVM_PbjFloatPlan *plan,
    unsigned int primary, const FVM_PbjFilterTextureBinding *bindings, size_t count,
    FVM_PbjFilterTextureSet *out);


/* EN: Callback for FVM_PbjFilterRender.extra. opaque is a live initialized
 * FVM_PbjFilterTextureSet. Sample with ZERO border, returning NOT_FOUND for
 * absent indices (including primary). result remains unchanged on error;
 * sample coordinates, filter and count have the fvm_pbj_texture_sample contract.
 * No allocation or managed references. Concurrent readers require immutable
 * storage and distinct writable results.
 * RU: Callback для FVM_PbjFilterRender.extra. opaque — живой инициализированный
 * FVM_PbjFilterTextureSet. Выборка с границей ZERO; NOT_FOUND для отсутствующих
 * индексов (включая основной). При ошибке result неизменен; координаты,
 * filter и count имеют контракт fvm_pbj_texture_sample. Без выделения и
 * управляемых ссылок. Параллельное чтение требует неизменяемого хранилища и
 * отдельных выходных буферов. */
FVM_API FVM_Result fvm_pbj_filter_texture_set_sample(void *opaque, unsigned int index,
    FVM_PbjTextureFilter filter, float x, float y, float *result, size_t count);

#ifdef __cplusplus
}
#endif
#endif
