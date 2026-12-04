/* Copyright (c) 2026 bhgv
 * EN: Private bindings and first-frame delivery for MovieClipLoader.
 * RU: Закрытые привязки MovieClipLoader и доставка события первого кадра.
 */
#ifndef FVM_MOVIE_LOADER_HPP
#define FVM_MOVIE_LOADER_HPP /* Standard MovieClipLoader internal declarations. */
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"

#define FVM_MOVIE_LOADER_VERSION_FLAGS 0x0100U /* Hide the MovieClipLoader global before SWF7. */


/* [GC:] EN: Stage the class and its prototype in the unpublished standard globals.
 * RU: Подготовить класс и его прототип в неопубликованных глобальных привязках. */
FVM_Result fvm_movie_loader_stage(FVM_Context *, fvm_movieclip_storage::Properties &);


/* [GC:] EN: Deliver onLoadInit after this clip and its first-frame children have executed.
 * RU: Доставить onLoadInit после выполнения кадра клипа и его дочерних шкал. */
FVM_Result fvm_movie_loader_init_frame(FVM_Context *, FVM_Object *, FVM_Object *);


/* EN: Return the stable transport ID of a loader method, or zero.
 * RU: Вернуть стабильный ID нативного метода загрузки или ноль. */
unsigned long fvm_movie_loader_callback_id(FVM_NativeFunction);


/* EN: Resolve an owned loader callback ID, or null.
 * RU: Восстановить обработчик загрузки по ID или вернуть null. */
FVM_NativeFunction fvm_movie_loader_callback_from_id(unsigned long);

#endif
