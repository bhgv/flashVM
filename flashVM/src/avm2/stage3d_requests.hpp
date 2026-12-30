/* Copyright (c) 2026 bhgv
 * EN: Native per-plane request FIFO; guest calls and reentrant events own no borrowed profile arguments.
 * RU: Нативная FIFO плоскости; гостевые вызовы и реентерабельные события не заимствуют аргументы профиля.
 */
#ifndef FVM_AVM2_STAGE3D_REQUESTS_HPP
#define FVM_AVM2_STAGE3D_REQUESTS_HPP
#include "stage3d_private.hpp"
#include "../core/runtime.hpp"

namespace fvm_avm2
{


/* EN: Owner-local bounded FIFO, no managed pointers. Each entry captures
 * its profile; callback reentry cannot change previously queued requests.
 * RU: Ограниченная FIFO владельца без управляемых ссылок. Запись хранит
 * профиль; повторный вход callback не меняет поставленные запросы. */
struct PlaneRequests
{
    Stage3DRequestKind profiles[PlanePendingLimit]; /* Queued profiles / Профили запросов. */
    int renderer[PlanePendingLimit]; /* Captured policy / Режим при вызове. */
    bool hardware[PlanePendingLimit]; /* Requires a GPU / Требуется GPU. */
    unsigned int head; /* Read index / Индекс чтения. */
    unsigned int count; /* Pending count / Число запросов. */
};


/* EN: Release the plane's native request storage on GC; no guest access.
 * RU: Освободить нативную очередь плоскости при GC, без доступа к гостю. */
inline void release_requests(void *opaque)
{
    delete static_cast<PlaneRequests *>(opaque);
}


/* EN: Borrow the native queue from a rooted live plane, owner thread.
 * RU: Заимствовать нативную очередь удерживаемой плоскости, поток владельца. */
inline PlaneRequests &requests(FVM_Object &plane)
{
    return *static_cast<PlaneRequests *>(plane.resource);
}


}
#endif
