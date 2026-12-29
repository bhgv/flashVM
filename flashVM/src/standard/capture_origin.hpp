/* Copyright (c) 2026 bhgv
 * [GC:] EN: Scope host capture enumeration and acquisition to a trusted movie URL.
 * RU: Ограничить перечисление и получение устройств URL доверенного фильма.
 */
#ifndef FVM_CAPTURE_ORIGIN_HPP
#define FVM_CAPTURE_ORIGIN_HPP /* Capture permission / Разрешение захвата. */
#include "../details/string.hpp"
#include "flashvm/flashvm.h"

namespace fvm_capture
{


/* [GC:] EN: Copy the explicit HTTP(S) source of a loaded AVM2 root on context.
 * Null movie selects legacy context-wide access. On error leave url unchanged.
 * RU: Скопировать явный адрес HTTP(S) корня AVM2 в context. Нулевой movie
 * задаёт прежний доступ всему контексту. При ошибке не менять url. */
FVM_Result permission(FVM_Context *context, FVM_Object *movie, fvm_detail::string &url);


/* [GC:] EN: Match the current ABC activation in context to the approved url.
 * Empty url denotes a context-wide source. Unknown scoped callers are denied.
 * RU: Сверить текущую активацию ABC в context с разрешённым url. Пустой url
 * означает весь контекст. Неизвестный вызывающий не получает адресный доступ. */
bool allowed(FVM_Context *context, const fvm_detail::string &url);


/* [GC:] EN: Is a camera visible to this activation? Never opens a device.
 * RU: Доступна ли камера текущему вызову? Устройство не открывается. */
bool camera_allowed(FVM_Context *context);


/* [GC:] EN: Is a microphone visible to this activation? Never starts capture.
 * RU: Доступен ли микрофон текущему вызову? Запись не запускается. */
bool microphone_allowed(FVM_Context *context);
}

#endif
