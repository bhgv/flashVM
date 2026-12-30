# Asynchronous controllable PCM queue

[Русский](STYX_RPC_PCM_QUEUE_WORKER.ru.md) · [API index](API_INDEX.md) · [Synchronous DQP1 client](STYX_RPC_PCM_QUEUE.md) · [Provider protocol](../../disVM/native/media/PLAYBACK_QUEUE.md)

The paired player owner must not wait on a remote sound device. This worker
owns the exact authorized DQP1 fid and uses a single bounded mailbox rather
than a second transport or an implicit hardware device. All network calls
run on the existing portable native-thread port; no VM/managed objects
cross that boundary. One send copies at most 4096 bytes of native S16.

A start acknowledgement means a thread started, not the device opened.
Poll until IDLE (opened paused/empty), enqueue a single operation, then poll
or take its completion on a later owner turn. Even if the worker has
completed, another request is refused until the owner takes the completion.
A full FIFO produces a confirmed [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) operation result with a
fresh valid status, not a terminal failure. A wire failure or missing
acknowledgement retires the device; there is no automatic replay. On retirement the worker completes the ordinary bounded open/clunk attempt itself, rather than scheduling deferred clunk on another thread. This orders exclusive device opens on a healthy transport; no caller on the VM owner waits for that operation.

```text
owner                       native worker              DisVM VFS provider
start  ------------------>  open/check paused  ----->  audioqueue RDWR
poll IDLE <---------------  verified snapshot  <-----  status
request SEND (copy) ------>  stage + commit      ---->  native FIFO
poll PENDING                 waits outside owner
take COMPLETE <-----------  verified status    <-----  status
request RESUME ---------->  resume + verify     ---->  same device
take COMPLETE <-----------  verified running
stop -------------------->  cancel/clunk        ---->  discard exact fid
```

The status is the last acknowledged software-FIFO snapshot, not an
extrapolated clock, and may be stale while PENDING. Do not treat mailbox
admission as playback or as an acknowledged clear/pause. The existing
synchronous SWF output backend requires acknowledged effects; the automatic
SWF mixer/stream binding is a separate next task.

## API and executable example

- [start](FVM_STYXRPC_PCM_QUEUE_WORKER_START.md)
- [request](FVM_STYXRPC_PCM_QUEUE_WORKER_REQUEST.md)
- [poll](FVM_STYXRPC_PCM_QUEUE_WORKER_POLL.md)
- [take](FVM_STYXRPC_PCM_QUEUE_WORKER_TAKE.md)
- [stop](FVM_STYXRPC_PCM_QUEUE_WORKER_STOP.md)
- [destroy](FVM_STYXRPC_PCM_QUEUE_WORKER_DESTROY.md)

Build FlashVM with OS ports and the matching hosted StyxRpc SDK. Run the
[runnable C wire acceptance](../../disVM/native/media/tests/queue_worker.c)
from the [hosted PCM build](../../disVM/native/media/README.md#build-and-configuration):

```sh
ctest -R 'disvm-pcm-queue-worker' --output-on-failure
```

The sample starts paused, proves copied sample lifetime, refuses a second
request until completion, confirms full-queue refusal, resumes, pauses,
clears, explicitly refreshes status and stops. The other modes verify
sticky native failure and disconnection. Session remains alive until
destroy. No real-time or physical DAC claims.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
<!-- source-links:end -->
