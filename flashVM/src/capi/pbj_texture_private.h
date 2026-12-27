/* Copyright (c) 2026 bhgv
 * EN: Shared shape validation for packed texture sampling and binding admission.
 * RU: Общая проверка формы упакованной текстуры при выборке и допуске привязки.
 */
#ifndef FVM_PBJ_TEXTURE_PRIVATE_H
#define FVM_PBJ_TEXTURE_PRIVATE_H
#include "flashvm/pbj_texture.h"


/* EN: Validate a borrowed view and required output channel count without
 * touching cells. Returns nonzero for exact positive shape, zero otherwise.
 * RU: Проверить заимствованный вид и нужное число каналов без чтения ячеек.
 * Ненулевой результат для точной положительной формы, иначе ноль. */
int pbj_texture_shape(const FVM_PbjTextureView *view, size_t count);
#endif
