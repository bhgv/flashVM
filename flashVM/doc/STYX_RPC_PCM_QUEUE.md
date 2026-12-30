# Explicit controllable paired PCM queue

[Русский](STYX_RPC_PCM_QUEUE.ru.md) · [API index](API_INDEX.md) · [DQP1 device](../../disVM/native/media/PLAYBACK_QUEUE.md) · [Tutorial](../../disVM/native/media/QUEUE_TUTORIAL.md)

Use this C89 host API when DisVM has granted one controllable playback path.
The adapter opens an exact RDWR fid, validates the in-fid format and capacity,
and translates native S16 blocks to little endian. Up to 4096 bytes per
submission (1024 stereo or 2048 mono sample frames). Full-queue refusal does
not stage a single byte. Commands are acknowledged, then verified with a new
status. Any uncertain effect retires the exact fid, without reopening or local
fallback. The status measures the device software FIFO, not the DAC or the
[asynchronous transport queue](STYX_RPC_PCM_ASYNC.md).

Call only from a serialized host I/O worker; each call may wait on the network.
No AS/SWF mixer binding is installed automatically. This is a separate
capability of the existing DisVM VFS, not another native device API.

[Asynchronous command worker](STYX_RPC_PCM_QUEUE_WORKER.md): operations without network waits on the owner.

- [open](FVM_STYXRPC_PCM_QUEUE_OPEN.md)
- [status](FVM_STYXRPC_PCM_QUEUE_STATUS.md)
- [send](FVM_STYXRPC_PCM_QUEUE_SEND.md)
- [pause](FVM_STYXRPC_PCM_QUEUE_PAUSE.md)
- [clear](FVM_STYXRPC_PCM_QUEUE_CLEAR.md)
- [close](FVM_STYXRPC_PCM_QUEUE_CLOSE.md)

Executable [wire test](../../disVM/native/media/tests/queue.c) demonstrates
each function. Build with the matching hosted StyxRpc SDK and
`FVM_ENABLE_STYXRPC=ON`.
