/* Copyright (c) 2026 bhgv
 * EN: Linux OSS provider for a host-selected DSP device.
 * RU: Linux OSS-провайдер выбранного хостом устройства DSP.
 */
#ifndef DVM_MEDIA_PCM_OSS_H
#define DVM_MEDIA_PCM_OSS_H

#include "pcm.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const DvmPcmDriver dvm_pcm_oss; /* State is a borrowed NUL-terminated host device path. */

#ifdef __cplusplus
}
#endif
#endif
