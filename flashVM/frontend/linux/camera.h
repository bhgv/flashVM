/* Copyright (c) 2026 bhgv
 * EN: Provide one explicitly selected V4L2 source to the Linux desktop player.
 * RU: Предоставить Linux-плееру явно выбранный источник V4L2.
 */
#ifndef FVM_LINUX_DESKTOP_CAMERA_H
#define FVM_LINUX_DESKTOP_CAMERA_H
#include "flashvm/avm1_camera.h"

typedef struct FVM_LinuxCamera FVM_LinuxCamera; /* Owned descriptor, mappings and decoded pixels. */


/* Check a borrowed /dev/videoN name without resolving or opening it. */
int fvm_linux_camera_path(const char *device);


/* EN: Print supported numbered YUYV device paths after read-only capability queries.
 * RU: Напечатать пути номерных устройств YUYV после чтения их возможностей. */
FVM_Result fvm_linux_camera_list(void);


/* Open the named device for nonblocking capture and register it in the borrowed owner context.
 * Set out to a new owned handle on success or null on error. Driver setup runs on the owner thread. */
FVM_Result fvm_linux_camera_open(FVM_Context *context, const char *device, FVM_LinuxCamera **out);


/* Read at most one available frame on the context owner. Return OK when empty, NOT_FOUND if the
 * device has stopped providing frames, or propagate a VM error. A null handle leaves the VM alone. */
FVM_Result fvm_linux_camera_poll(FVM_LinuxCamera *camera, FVM_Context *context);


/* Stop capture, close the descriptor and free the owned handle. Null is accepted. */
void fvm_linux_camera_close(FVM_LinuxCamera *camera);
#endif
