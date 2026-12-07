/* Copyright (c) 2026 bhgv
 * EN: Install private SWF playback for the paired window's ActionScript owner.
 * RU: Подключить отдельное проигрывание SWF владельцу ActionScript парного окна.
 */
#ifndef FVM_PAIRED_PLAYER_PREVIEW_H
#define FVM_PAIRED_PLAYER_PREVIEW_H
#include "flashvm/value.h"

#define FVM_PAIRED_MOVIE_BYTES (4U * 1024U * 1024U) /* Uncompressed authoring and preview budget. */

#ifdef __cplusplus
extern "C" {
#endif


/* [GC:] EN: Add the preview factory to a rooted host-input object in context.
 * RU: Добавить создание предпросмотра в удержанный объект ввода контекста. */
FVM_Result fvm_paired_preview_install(FVM_Context *context, FVM_Object *input);


/* [GC:] EN: Register the debugger's factory on the owner's existing root.
 * RU: Зарегистрировать конструктор отладки на существующем корне владельца. */
FVM_Result fvm_paired_debug_movie_install(FVM_Context *context, FVM_Object *input);

#ifdef __cplusplus
}
#endif
#endif
