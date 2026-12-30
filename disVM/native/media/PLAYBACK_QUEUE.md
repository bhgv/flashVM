# Controllable PCM playback over DisVM VFS

[Русский](PLAYBACK_QUEUE.ru.md) · [Device service](README.md) · [API](REFERENCE.md) · [Tutorial](QUEUE_TUTORIAL.md) · [FlashVM client](../../../flashVM/doc/STYX_RPC_PCM_QUEUE.md)

The optional `audioqueue` file supplies a controllable playback FIFO on **one**
opened RDWR fid. DisVM decides where and whether it is mounted. Unlike the
legacy `audio` byte stream, it opens paused and empty. The hosted provider
publishes the extra node only for an explicit playback grant and a complete
queue driver. SDL2 implements it; OSS and capture-only grants do not advertise it.
A separately opened fid cannot inspect or change another device's queue.

## DQP1 wire contract

Use ordinary positional Styx file operations, not a second RPC transport.
The format is interleaved S16LE, 8000–192000 Hz, mono or stereo.
A frame contains two bytes per channel. Read a 40-byte snapshot at offset zero;
if fragmented, continue reading consecutive offsets on the same exclusive fid.
Writes invalidate any unfinished snapshot. Reading at or beyond byte 40 returns EOF.

| Offset | Type (little endian) | Meaning |
| --- | --- | --- |
| 0 | 4 bytes | ASCII DQP1 |
| 4 | u32 | Sample rate |
| 8 | u32 | Channels |
| 12 | u32 | Flags: bit 0 = paused; other bits zero |
| 16 | u32 | FIFO capacity in sample frames, 1–262144 |
| 20 | u32 | Currently queued sample frames, no more than capacity |
| 24 | u32 | Staged but not submitted bytes, 0–4096 |
| 28 | u32 | Reserved, zero |
| 32 | u64 | Next staging byte offset (starts at 0) |

Write consecutive bytes below offset 2^62, up to 4096 staged bytes at once.
Fragmentation across negotiated Styx messages does not submit anything to the
sound device. Submit a whole nonempty frame-aligned block by writing exactly
one byte of value 1 at the following offsets:

| Offset | Operation | Effect |
| --- | --- | --- |
| 2^62 + 0 | commit | Submit all staged bytes to the native queue if space permits. Confirmed zero count means no room; staging remains. |
| 2^62 + 1 | pause | Pause this device; require no staged bytes. |
| 2^62 + 2 | resume | Resume this device; require no staged bytes. |
| 2^62 + 3 | clear | Discard staged and native queued bytes. |

The staging cursor is monotonic, even across clear. Never replay a command or
staging write after loss of acknowledgement. Close the exact fid and report
failure. Malformed commands, wrong offsets and partial frames are rejected.
A failed native operation or observed cancellation during transfer retires
the device. Closing discards the queue; it does not drain. Serialize all
operations on a fid and do not share its positional cursor between owners.
The SDK provides a strict [status codec](../../../lib/styxrpc/PCM_QUEUE.md).

## What the status measures

SDL2 reports actual queued software bytes, not transport backlog. It can
remove frames before the physical DAC presents them. Pause/clear affect the
SDL device and its software queue; they cannot retract samples already
handed to hardware. The queue is bounded to 32768 bytes per SDL open.
This is the foundation for a paired mixer, not yet automatic SWF mixing
or a physical presentation clock. The native DisVM runtime currently supports
signed native-long seek; the tested Linux64 target can address the command
offsets. Windows/macOS/Android native runtime/host device acceptance remains
separate. Never fall back to local FlashVM hardware in paired mode.
