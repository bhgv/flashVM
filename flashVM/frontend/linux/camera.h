/* Copyright (c) 2026 bhgv
 * EN: Provide one explicitly selected V4L2 source to the Linux desktop player.
 * RU: Предоставить Linux-плееру явно выбранный источник V4L2.
 */
#ifndef FVM_LINUX_DESKTOP_CAMERA_H
#define FVM_LINUX_DESKTOP_CAMERA_H
#include "camera_device.h"


/* Open the named device for nonblocking capture and register it in the borrowed owner context.
 * Set out to a new owned handle on success or null on error. Driver setup runs on the owner thread. */
FVM_Result fvm_linux_camera_open(FVM_Context *context, const char *device, FVM_LinuxCamera **out);


/* Read at most one available frame on the context owner. Return OK when empty, NOT_FOUND if the
 * device has stopped providing frames, or propagate a VM error. A null handle leaves the VM alone. */
FVM_Result fvm_linux_camera_poll(FVM_LinuxCamera *camera, FVM_Context *context);


#endif
