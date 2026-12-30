# Camera capture in the DisVM namespace

[Русский](CAMERA.ru.md) · [Media services](README.md) · [Paired FlashVM camera](../../../flashVM/doc/STYX_RPC_PLAYER_CAMERA.md)

## Architecture

A camera provider publishes ordinary files in a delegated StyxRPC directory. DisVM chooses the mount and permissions; FlashVM reads the exact authorized path, not a local device. Each open captures a fixed geometry. A separate backend may be local to a terminal or elsewhere. No new Styx message type, VM handle or device permission model is required.

| File | Mode | Contract |
| --- | --- | --- |
| `camera` | Read-only, 0444 | Sequential tight RGBA8 pictures. R,G,B,A bytes per pixel, rows top to bottom. No header between pictures. |
| `cameractl` | Read-only, 0444 | Canonical ASCII metadata: `enc rgba8\nwidth W\nheight H\n` with decimal dimensions and final newline. |

The frame size is W × H × 4 bytes, with each dimension 1–1920 pixels. Stream offset starts at zero and advances by acknowledged bytes. A read may return only the remainder of the current picture; subsequent reads complete the next picture. No seek into the stream, no writes, no automatic format change. A provider must deliver one complete frame into its owned per-fid buffer before exposing bytes. The buffer may contain a partial unread suffix while the consumer is delayed. There is no frame timestamp in this profile.

A read of one byte at offset 128 on the control fid optionally returns 0 (a clunked deferred data request still retains its cookie) or 1 (none). The canonical stat size and ordinary sequential EOF remain unchanged. Other reads beyond metadata return EOF. This is a conservative [retirement observation](../../../lib/styxrpc/reference/server_io_retiring.md), not the status of physical hardware. Data reads run in the hosted server's deferred worker; Tflush cancels the exact request and the provider must check cancellation while waiting for capture. An uncertain transfer retires the stream: a consumer must not replay it. The provider owns finalization and closes the device after the deferred callback returns.

## Linux V4L2 provider

The optional `disvm-camera-device` executable uses the existing native [V4L2 device and SDL conversion](../../../flashVM/frontend/linux/camera_device.c) from FlashVM's standalone frontend, without linking the VM. It supports the existing progressive single-plane MMAP YUYV path, converts to RGBA8, and rejects driver-negotiated dimensions different from the grant. It does not expose a USB device automatically, and uses no alternative source after refusal.

Build with CMake 3.10, after installing the project's StyxRPC SDK into a known prefix:

```sh
mkdir -p build-media
cd build-media
cmake ../disVM/native/media -DCMAKE_PREFIX_PATH="$SDK" \
  -DDVM_MEDIA_HOSTED=ON -DDVM_MEDIA_SDL2=ON -DDVM_MEDIA_V4L2=ON
cmake --build .
ctest --output-on-failure
```

The V4L2 option defaults ON on Linux with SDL2 enabled. Non-Linux builds can use the portable tree with an independently supplied driver; they must not advertise this Linux backend.

The launcher of the authorized device service passes an already-connected file descriptor:

```sh
disvm-camera-device "$FD" /dev/video0 640 480
```

Here FD (at least 3) is a connected, inherited descriptor, not a device number or arbitrary file descriptor. The service publishes the chosen geometry; the hardware is opened only when an authorized reader opens the data file. This command alone does not mount it into DisVM. Mount this directory in the chosen namespace using the existing [delegated mount mechanism](TUTORIAL.md). No local camera fallback is allowed in paired FlashVM.

## C driver API

- [dvm_camera_tree_create](reference/dvm_camera_tree_create.md) — create immutable tree and bind a driver.
- [dvm_camera_tree_serve](reference/dvm_camera_tree_serve.md) — attach to an owned connected transport.
- [dvm_camera_tree_destroy](reference/dvm_camera_tree_destroy.md) — release publication after all servers.
- [Deterministic driver example](tests/camera_fixture.c) — two patterned pictures, exact cancellation and exclusive close.

## Acceptance and limits

The wire test uses a separate provider process and actual ordinary reads through a small Styx message size, mismatched offsets and write refusal. The mounted Limbo test reads the same frames through actual DisVM Sys in interpreter and JIT. The FlashVM test compares complete pixels in an AVM1 camera, including pause/resume, movie replacement and mismatched geometry. Tests do not establish physical camera availability, capture clock or throughput. Windows/macOS/Android native provider implementations and their physical acceptance remain open. Format/rate negotiation, source timestamps, compressed frames and AVM2-scoped paired grants remain separate tasks.
