/* Copyright (c) 2027 bhgv
 * EN: Private CPU draw for the preview's two fixed passthrough attributes.
 * RU: Закрытый вывод CPU для двух атрибутов с прямой передачей на просмотре.
 */
#ifndef FVM_GRAPHICS_PREVIEW_DRAW_H
#define FVM_GRAPHICS_PREVIEW_DRAW_H
#include "graphics_draw_private.h"

#define FVM_PREVIEW_PACKED_BYTES 32U /* Eight little-endian floats / Восемь чисел float LE. */
#define FVM_PREVIEW_LANE_BYTES 4U    /* One binary32 lane / Один компонент binary32. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Draw count triangles from bytes of packed XYZW/RGBA on the private
 * preview device. Borrow inputs through return, preserve work polls with
 * state, reject other shaders and commit color/depth together on success.
 * RU: Вывести count треугольников из bytes байтов packed XYZW/RGBA в
 * устройстве просмотра. Заимствовать вход на время вызова, учитывать work
 * со state. Отклонить иные шейдеры, обновить цвет и глубину при успехе. */
FVM_Result fvm_draw_preview_packed(FVM_GraphicsDevice *device, const unsigned char *packed,
    size_t bytes, size_t count, FVM_GraphicsDrawWork work, void *state);

#ifdef __cplusplus
}
#endif
#endif
