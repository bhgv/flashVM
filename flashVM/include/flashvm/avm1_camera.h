/* Copyright (c) 2026 bhgv
 * EN: Expose one host-authorized capture source to the AVM1 Camera class.
 * RU: Предоставить классу Camera AVM1 один разрешённый хостом источник захвата.
 */
#ifndef FLASHVM_AVM1_CAMERA_H
#define FLASHVM_AVM1_CAMERA_H /* Public C89 camera input boundary. */
#include "multimedia.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_AVM1_CAMERA_NAME_MAX_BYTES 1024U /* Maximum UTF-8 bytes in the host's display name. */


/* [GC:] EN: Register an explicitly authorized camera after standard installation on the context
 * owner. Copy a nonempty UTF-8 display name, or pass null to revoke the source and clear attached
 * surfaces. The host owns the device lifecycle. Revocation can call the prior Camera.onStatus.
 * RU: Зарегистрировать разрешённую камеру после установки стандартной библиотеки в потоке-владельце.
 * Скопировать непустое имя UTF-8 либо передать null для отключения и очистки связанных поверхностей.
 * Устройством управляет хост. Отключение может вызвать Camera.onStatus прежнего экземпляра. */
FVM_API FVM_Result fvm_avm1_set_camera_source(FVM_Context *, const char *name);


/* [GC:] EN: Copy one borrowed FVM_MEDIA_VIDEO RGBA frame at an owner-thread safe point.
 * A null frame mutes the current source and clears its pictures. The binding is retained.
 * Mute state changes can invoke an optional Camera.onStatus callback.
 * RU: Скопировать заимствованный кадр RGBA FVM_MEDIA_VIDEO в безопасной точке потока-владельца.
 * Null отключает вывод текущего источника и очищает кадры, сохраняя регистрацию.
 * При изменении muted может быть вызван обработчик Camera.onStatus. */
FVM_API FVM_Result fvm_avm1_camera_frame(FVM_Context *, const FVM_MediaFrame *);
#ifdef __cplusplus
}
#endif
#endif
