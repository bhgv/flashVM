# Camera in the DisVM-paired FlashVM player

[Русский](STYX_RPC_PLAYER_CAMERA.ru.md) · [Camera service](../../disVM/native/media/CAMERA.md) · [Paired player](STYX_RPC_PLAYER.md) · [R54](AIR_COMPATIBILITY_ROADMAP.md)

The player accepts an explicitly granted fixed RGBA8 stream from DisVM. It never opens a native camera as fallback. The authorized provider can execute on a terminal or another host. The standalone frontend remains independent.

## Launch and try

```sh
flashvm_styx_player --fd "$FD" --camera devices/camera devices/cameractl 640 480
```

The fd is the connected descriptor supplied by the existing paired launcher. Mount and delegate the provider directory first. These paths are examples, not defaults. The option also works with `--listen`, `--connect`, and `--daemon`; it is rejected for FlashVM-to-FlashVM `--peer`.

| Argument | Meaning |
| --- | --- |
| DATA | Relative mounted VFS path to fixed RGBA8 frame stream. |
| CTL | Distinct relative path to its immutable canonical metadata. |
| WIDTH / HEIGHT | Exact decimal pixel dimensions, 1–1920 each. |

In an AS2 movie containing an authored Video instance named `preview`, attach the camera on the first frame:

```actionscript
var camera = Camera.get();
if (camera != null) {
    preview.attachVideo(camera);
}
```

`Camera.get()` returns the registered source, not proof of available hardware. The VM's existing camera path publishes the copied frames to Video and to an attached NetStream. Camera.muted changes when the source becomes active. If the authorized source cannot be opened, the player revokes it; a subsequent Camera.get returns null. `Camera.setMode` is only a preference in this fixed-format deployment: it cannot change the granted geometry or choose another device. Camera width/height report actual received geometry. Without `--camera` the paired player does not grant a camera.

## Scheduling and lifetime

- The camera worker validates the exact ctl text and checks the optional retirement byte (offset 128) before one ordinary open of DATA. Poll at 10 ms intervals for up to 1000 ms, plus configured individual RPC deadlines; no repeated data open. First EOF on the retirement query permits older/simple fixed-format providers without the observation.
- The worker reads one full picture using the existing cancellable VFS client. A 1920×1920 RGBA8 picture occupies 14,745,600 bytes. Three reusable buffers (scratch, latest complete picture, owner view) allow exchange without copying under the lock. A newer complete picture can replace an unread older one; partial pictures are never published.
- The owner dispatches at most one frame per poll (two polling points per player iteration), never performs camera I/O or joins a running reader. While a worker is alive, idle wait is at most 10 ms. Running movies with the explicit camera grant request capture; pause and movie replacement retire the prior reader. Pause mutes on the resumed owner turn; a new generation does not receive old pixels.
- On EOF, malformed metadata, transfer error or disconnect, the worker retires the fid and the owner revokes the source for that movie. No fallback or implicit retry. No native capture on the player host.
- A frame uses the VM's existing RGBA copy and receipt-time behavior. No device timestamps or exact physical capture rate are supplied. AVM2's URL-scoped grant remains a separate API, not supplied by this launch option.

## Verification

The [wire fixture](../tests/styxrpc/player-camera-wire.cpp) executes AVM1 Camera.get and Video.attachVideo in a source-authored SWF and compares every backing bitmap byte in interpreter and JIT, using the native owner, a separate DisVM camera provider with deterministic pixels and delayed close, small messages, pause/resume, replacement and mismatched geometry. The [mounted Limbo example](../../disVM/native/media/tests/mounted_camera.b) exercises ordinary file reads. This is not a physical camera acceptance test. Native Linux provider is available as an optional build; Windows, macOS and Android and device measurements remain open.
