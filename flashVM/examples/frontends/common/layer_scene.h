/* Copyright (c) 2026 bhgv
 * EN: Shared scene, with no window system or renderer dependency.
 * RU: Общая сцена без зависимости от оконной системы и рендерера.
 */
#ifndef FLASHVM_EXAMPLE_LAYER_SCENE_H
#define FLASHVM_EXAMPLE_LAYER_SCENE_H
#include "flashvm/movieclip.h"

#define DESKTOP_WIDTH 640U  /* Fixed stage width in logical pixels. */
#define DESKTOP_HEIGHT 360U /* Fixed stage height in logical pixels. */

/* EN: Set a number on a borrowed clip in the VM context. Return the VM status.
 * RU: Записать число в заимствованный клип контекста VM. Вернуть статус VM. */
FVM_Result layer_scene_number(FVM_Context *context, FVM_Object *clip, const char *name, double value);

/* EN: Populate the borrowed root in context. Return the attached window and its
 * initial pose through output pointers. A failed scene may be partly populated.
 * RU: Заполнить заимствованный корень в контексте. Вернуть через указатели
 * дочернее окно и его преобразование. При ошибке сцена может быть частичной. */
FVM_Result layer_scene_create(FVM_Context *context, FVM_Object *root, FVM_Object **window, FVM_Affine *pose);
#endif
