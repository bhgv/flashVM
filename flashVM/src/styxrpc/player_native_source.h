/* Copyright (c) 2026 bhgv
 * EN: Resolve a recorded offset in either installed IDE binary.
 * RU: Сопоставлять записанное смещение с одним из бинарников IDE.
 */
#ifndef FVM_PLAYER_NATIVE_SOURCE_H
#define FVM_PLAYER_NATIVE_SOURCE_H /* Private application symbol lookup. */
#include "flashvm/flashvm.h"


/* EN: Register the native-frame resolver on the caller-rooted host input.
 * RU: Подключить разрешение нативных кадров к удерживаемому объекту ввода. */
FVM_Result fvm_player_native_source_install(FVM_Context *context, FVM_Object *host);

#endif
