/* Copyright (c) 2026 bhgv
 * EN: Device-independent decoded ATF image layout.
 * RU: Разметка декодированного ATF без устройства.
 */
#ifndef FVM_GRAPHICS_ATF_IMAGE_PRIVATE_H
#define FVM_GRAPHICS_ATF_IMAGE_PRIVATE_H
#include "graphics_atf_private.h"


/* EN: One allocation, exact packed RGBA8 bytes immediately after descriptor.
 * RU: Одно выделение, точные плотные RGBA8-байты после дескриптора. */
struct FVM_GraphicsAtfImage
{
    FVM_GraphicsAtfInfo info; /* Immutable metadata / Неизменяемые метаданные. */
};


#endif
