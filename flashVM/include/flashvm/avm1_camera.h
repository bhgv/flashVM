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


/* EN: Requested camera geometry and frame rate, expressed in device units.
 * RU: Запрошенные размеры и частота кадров в единицах устройства. */
typedef struct FVM_AVM1CameraMode
{
    size_t struct_size;  /* Set to sizeof(FVM_AVM1CameraMode) before reading. */
    unsigned int width;  /* Requested width in pixels. */
    unsigned int height; /* Requested height in pixels. */
    double fps;          /* Requested frames per second. */
    int favor_area;      /* Prefer geometry over frame rate when choosing between native modes. */
} FVM_AVM1CameraMode;


/* [GC:] EN: Register an explicitly authorized camera after standard installation on the context
 * owner. Copy a nonempty UTF-8 display name, or pass null to revoke the source and clear attached
 * surfaces. The host owns the device lifecycle. Revocation can call the prior Camera.onStatus.
 * RU: Зарегистрировать разрешённую камеру после установки стандартной библиотеки в потоке-владельце.
 * Скопировать непустое имя UTF-8 либо передать null для отключения и очистки связанных поверхностей.
 * Устройством управляет хост. Отключение может вызвать Camera.onStatus прежнего экземпляра. */
FVM_API FVM_Result fvm_avm1_set_camera_source(FVM_Context *, const char *name);


/* [GC:] EN: Replace the host camera source on the idle owner of context. Copy
 * nonempty UTF-8 name and the exact trusted HTTP(S) URL of retained AVM2 root
 * movie after initialization. Limit enumeration and acquisition to that URL.
 * Bad arguments return INVALID_ARGUMENT, absent source NOT_FOUND, unsupported
 * URL UNSUPPORTED, allocation failure OUT_OF_MEMORY. Replacement can notify the
 * old device after commit. Revoke with fvm_avm1_set_camera_source(context, 0).
 * RU: Между вызовами скрипта у владельца context заменить источник камеры.
 * Копируются непустое имя name в UTF-8 и точный доверенный URL HTTP(S)
 * удерживаемого инициализированного корня AVM2 movie. Перечисление и выдача
 * доступны по этому URL. Ошибки аргументов дают INVALID_ARGUMENT, отсутствие
 * адреса — NOT_FOUND, неподдерживаемый URL — UNSUPPORTED, нехватка памяти —
 * OUT_OF_MEMORY. После замены возможно уведомление прежнего устройства.
 * Для отзыва вызвать fvm_avm1_set_camera_source(context, 0). */
FVM_API FVM_Result fvm_avm2_set_camera_source_for_movie(FVM_Context *context,
    FVM_Object *movie, const char *name);


/* [GC:] EN: Copy one borrowed FVM_MEDIA_VIDEO RGBA frame at an owner-thread safe point.
 * A null frame mutes the current source and clears its pictures. The binding is retained.
 * Mute state changes can invoke an optional Camera.onStatus callback.
 * RU: Скопировать заимствованный кадр RGBA FVM_MEDIA_VIDEO в безопасной точке потока-владельца.
 * Null отключает вывод текущего источника и очищает кадры, сохраняя регистрацию.
 * При изменении muted может быть вызван обработчик Camera.onStatus. */
FVM_API FVM_Result fvm_avm1_camera_frame(FVM_Context *, const FVM_MediaFrame *);


/* [GC:] EN: Take the latest Camera.setMode request of the current source
 * between owner-thread callbacks. Clear it on success; leave out unchanged
 * on failure. No capture, allocation or script calls. NOT_FOUND means no request.
 * RU: Забрать последний запрос Camera.setMode текущего источника между
 * вызовами сценария в потоке владельца. При успехе снять запрос. При ошибке
 * out не меняется. Без захвата, выделения памяти и вызова сценария. */
FVM_API FVM_Result fvm_avm1_camera_take_mode(FVM_Context *, FVM_AVM1CameraMode *out);


/* [GC:] EN: Take the current source's latest Camera.setCursor request between owner
 * callbacks. Write 0 or 1 only on success. NOT_FOUND means no pending request.
 * Capture providers that include a cursor can apply this preference to future pictures.
 * RU: Забрать последний запрос Camera.setCursor текущего источника между вызовами
 * сценария в потоке владельца. Записать 0 или 1 только при успехе.
 * NOT_FOUND означает отсутствие запроса. Источник захвата может учесть запрос в следующих кадрах. */
FVM_API FVM_Result fvm_avm1_camera_take_cursor(FVM_Context *, int *visible);
#ifdef __cplusplus
}
#endif
#endif
