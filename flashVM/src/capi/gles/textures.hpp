/* Copyright (c) 2026 bhgv
 * EN: Private sampler snapshot boundary for a single GLES draw.
 * RU: Закрытый интерфейс снимков семплеров одной отрисовки GLES.
 */
#ifndef FLASHVM_GLES_TEXTURES_HPP
#define FLASHVM_GLES_TEXTURES_HPP
#include "shaders.hpp"


/* EN: Upload active samplers to draw, borrowing device state synchronously.
 * On failure draw owns all partial names. Use only in cache's current context.
 * RU: Синхронно загрузить активные семплеры в draw, заимствуя состояние устройства.
 * При ошибке draw владеет всеми созданными именами. Только в текущем контексте кеша. */
bool fvm_gles_bind_textures(const FvmGl *gl, FVM_GraphicsDevice *device,
    FvmGlesProgram *draw, const FvmGlesCache *cache);

#endif
