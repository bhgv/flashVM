/* Copyright (c) 2026 bhgv
 * EN: Private GLES color attachment transaction for RGBA8 and half output slots.
 * RU: Закрытая транзакция цветовых целей RGBA8 и half для выходов GLES.
 */
#ifndef FVM_GLES_TARGET_COLORS_HPP
#define FVM_GLES_TARGET_COLORS_HPP

#include "target.hpp"


/* EN: Check draw-buffer/attachment counts, format masks and sparse planes.
 * No GL names or host allocations; false selects CPU.
 * RU: Проверить число целей, маски форматов и разреженные плоскости.
 * Без выделения GL/памяти; при false используется CPU. */
bool fvm_gles_colors_supported(const FvmGl *gl, const FvmDrawTarget *target);


/* EN: Create a texture for plane (borrowed target-sized pixels), attach
 * unless attachment is GL_NONE. name owns the result even on failure.
 * RU: Создать текстуру из заимствованной плоскости нужного размера, прикрепить
 * если attachment не GL_NONE. name владеет текстурой даже при отказе. */
bool fvm_gles_attach_image(const FvmGl *gl, const FvmDrawTarget *target, GLuint &name,
    GLenum attachment, GLint storage, GLenum format, GLenum type, const void *plane);


/* EN: Attach all selected colors at their exact output locations and
 * allocate pending readback. out is initially zeroed; release on failure.
 * RU: Прикрепить выбранные цвета на точные позиции выходов, выделить
 * память чтения. out обнулён; при отказе нужен release. */
bool fvm_gles_attach_colors(const FvmGl *gl, FvmDrawTarget *target, FvmGlesTarget *out);


/* EN: Read all colors into state, then select only oc0 for depth encoding.
 * On failure none of target is modified.
 * RU: Прочитать все цвета в state, оставить только oc0 для упаковки глубины.
 * При отказе target не изменён. */
bool fvm_gles_read_colors(const FvmGl *gl, const FvmDrawTarget *target, FvmGlesTarget *state);


/* EN: Infallible copy after all color and depth readback has succeeded.
 * RU: Копирование без отказа после успешного чтения цвета и глубины. */
void fvm_gles_commit_colors(FvmDrawTarget *target, const FvmGlesTarget *state);


/* EN: Release partial or complete color staging in the current GL context.
 * RU: Освободить полные или частичные цветовые копии в текущем GL-контексте. */
void fvm_gles_release_colors(const FvmGl *gl, FvmGlesTarget *state);

#endif
