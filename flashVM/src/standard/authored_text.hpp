/* Copyright (c) 2026 bhgv
 * EN: Install a live TextField from a read-only SWF authoring template.
 * RU: Установка живого TextField из шаблона SWF без пользовательского ввода.
 */
#ifndef FVM_AUTHORED_TEXT_HPP
#define FVM_AUTHORED_TEXT_HPP /* Guard the private timeline instantiation hook. */
#include "flashvm/flashvm.h"


/* [GC:] EN: Make a fresh TextField from a private symbol in the owning context.
 * The unpublished clip state retains the field on success. A device field
 * requires a registered family. An outline field retains its authored face.
 * RU: Создать TextField из внутреннего символа. При успехе неопубликованное
 * состояние клипа удерживает поле. Для системного поля нужен зарегистрированный
 * шрифт. Поле с контурами сохраняет встроенный шрифт. */
FVM_Result fvm_movieclip_attach_authored_text(FVM_Context *context, FVM_Object *symbol, FVM_Object *clip_state);
#endif
