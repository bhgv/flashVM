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


/* [GC:] EN: Install preview and debugger factories on rooted host input. When
 * the context has a paired terminal, install its copied Test Movie methods too.
 * RU: Установить создание предпросмотра и отладчика на удержанном объекте
 * ввода. При наличии парного терминала добавить методы обмена Test Movie. */
FVM_API FVM_Result fvm_paired_preview_install(FVM_Context *context, FVM_Object *input);

#ifdef __cplusplus
}
#endif
#endif
