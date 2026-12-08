/* Copyright (c) 2026 bhgv
 * EN: Expose private SWF playback and debugging to a host's ActionScript owner.
 * RU: Подключить отдельное проигрывание и отладку SWF владельцу ActionScript.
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
FVM_API FVM_Result fvm_paired_preview_install(FVM_Context *context, FVM_Object *input);

#ifdef __cplusplus
}
#endif
#endif
