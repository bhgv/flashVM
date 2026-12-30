/* Copyright (c) 2026 bhgv
 * EN: Shared Linux V4L2/YUYV capture without a VM context.
 * RU: Общий захват Linux V4L2/YUYV без контекста VM.
 */
#ifndef FVM_LINUX_CAMERA_DEVICE_H
#define FVM_LINUX_CAMERA_DEVICE_H
#include "flashvm/avm1_camera.h"

typedef struct FVM_LinuxCamera FVM_LinuxCamera; /* Owned descriptor, mappings and decoded pixels. */


/* EN: Validate a borrowed /dev/videoN path without resolving or opening it.
 * RU: Проверить путь /dev/videoN без разрешения или открытия. */
int fvm_linux_camera_path(const char *device);


/* EN: List supported numbered YUYV devices after read-only capability queries.
 * RU: Перечислить номерные устройства YUYV после чтения возможностей. */
FVM_Result fvm_linux_camera_list(void);


/* EN: Open explicit device with requested initial geometry/rate, possibly
 * negotiated by driver. Output owned handle or NULL. No VM access.
 * RU: Открыть явное устройство с запрошенными размерами/частотой, возможно
 * согласованными драйвером. Выдать собственный handle или NULL. Без VM. */
FVM_Result fvm_linux_camera_open_device(const char *device, const FVM_AVM1CameraMode *initial,
    FVM_LinuxCamera **out);


/* EN: Inspect negotiated geometry without I/O.
 * RU: Проверить согласованные размеры без I/O. */
int fvm_linux_camera_matches(const FVM_LinuxCamera *camera, unsigned width, unsigned height);


/* EN: Apply a validated mode with legacy rollback semantics, device owner only.
 * RU: Применить проверенный режим с прежней семантикой отката, только владелец. */
FVM_Result fvm_linux_camera_change_mode(FVM_LinuxCamera *camera, const FVM_AVM1CameraMode *mode);


/* EN: Nonblocking dequeue one picture; OK with NULL when none. Borrow frame
 * and RGB bytes until next read/change/close. No VM access.
 * RU: Неблокирующе получить один кадр; OK с NULL, когда нет кадра.
 * Кадр и байты заимствованы до следующего read/change/close. Без VM. */
FVM_Result fvm_linux_camera_read(FVM_LinuxCamera *camera, const FVM_MediaFrame **out);


/* EN: Stop capture, close descriptor and free owned handle; NULL accepted.
 * RU: Остановить захват, закрыть дескриптор и освободить handle; NULL допустим. */
void fvm_linux_camera_close(FVM_LinuxCamera *camera);

#endif
