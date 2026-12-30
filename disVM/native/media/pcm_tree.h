/* Copyright (c) 2026 bhgv
 * EN: Publish an authorized PCM device as an ordinary StyxRPC directory.
 * RU: Публикация авторизованного PCM-устройства обычным каталогом StyxRPC.
 */
#ifndef DVM_MEDIA_PCM_TREE_H
#define DVM_MEDIA_PCM_TREE_H

#include "pcm.h"
#include "styxrpc/serve.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DvmPcmTree DvmPcmTree; /* Owned immutable device publication. */


/* EN: Create one publication with explicitly granted directions and format.
 * Driver and state are borrowed until destroy; no device opens yet.
 * RU: Создать публикацию с явно выданными направлениями и форматом.
 * Driver и state заимствованы до destroy; устройство ещё не открывается. */
DvmPcmTree *dvm_pcm_tree_create(const DvmPcmDriver *driver, void *state,
    unsigned directions, DvmPcmFormat format);


/* EN: Start a server on the delegated owned phy; the server borrows tree.
 * Return NULL on failure. Enable deferred audio transfers with cancellation.
 * RU: Запустить сервер на выданном phy (владение передаётся), tree заимствован.
 * Вернуть NULL при отказе. Включить отложенные аудиооперации с отменой. */
StyxRpcServer *dvm_pcm_tree_serve(DvmPcmTree *tree, struct RemotePhy *phy);


/* EN: Free a publication only after its server and fids have closed.
 * RU: Освободить публикацию только после закрытия сервера и всех fid. */
void dvm_pcm_tree_destroy(DvmPcmTree *tree);

#ifdef __cplusplus
}
#endif
#endif
