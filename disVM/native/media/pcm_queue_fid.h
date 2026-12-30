/* Copyright (c) 2026 bhgv
 * EN: Internal DQP1 fid transaction state.
 * RU: Внутреннее состояние транзакций DQP1 fid.
 */
#ifndef DVM_MEDIA_PCM_QUEUE_FID_H
#define DVM_MEDIA_PCM_QUEUE_FID_H
#include "pcm_queue_driver.h"

typedef struct DvmPcmQueueFid DvmPcmQueueFid;

int dvm_pcm_queue_driver_valid(const DvmPcmQueueDriver *driver);
DvmPcmQueueFid *dvm_pcm_queue_fid_open(const DvmPcmQueueDriver *driver, void *state, DvmPcmFormat format);
int dvm_pcm_queue_fid_read(DvmPcmQueueFid *fid, uint64_t offset, void *bytes, size_t size,
    size_t *used, DvmPcmCancel cancel, void *state);
int dvm_pcm_queue_fid_write(DvmPcmQueueFid *fid, uint64_t offset, const void *bytes, size_t size,
    size_t *used, DvmPcmCancel cancel, void *state);
void dvm_pcm_queue_fid_close(DvmPcmQueueFid *fid);
#endif
