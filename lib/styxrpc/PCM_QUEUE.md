# DQP1 PCM queue status codec

[Русский](PCM_QUEUE.ru.md) · [SDK](README.md) · [Provider protocol](../../disVM/native/media/PLAYBACK_QUEUE.md)

The C99 SDK shares one strict 40-byte little-endian status format between
the device and native clients. Normal Styx positional I/O is unchanged.
The codec does not open a file, authorize access or move sound data.

- [styxrpc_pcm_queue_encode](reference/styxrpc_pcm_queue_encode.md)
- [styxrpc_pcm_queue_decode](reference/styxrpc_pcm_queue_decode.md)

See the runnable [wire test](../../disVM/native/media/tests/queue.c).
