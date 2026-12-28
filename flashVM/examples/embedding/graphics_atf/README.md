# Decode an ATF texture on the CPU

[Русский](README.ru.md) · [ATF format](../../../doc/GRAPHICS_ATF.md) · [Source](main.c)

The source embeds six original assets: red DXT1, opaque green ETC1, dual ETC1 green with alpha 70 and PVRTC1 with straight alpha, raw v3 red with an additional ETC2 slot, and raw v3 ETC2/EAC red with alpha 137. Decode an owned immutable image before creating the device, copy its metadata,
create the exact CPU texture, upload all mip data atomically with zero scratch,
verify every pixel and clean up device and image independently. No GPU or installed ATF converter.

From repository root, using GCC and the standard math library:

```sh
gcc -std=c90 -IflashVM/include flashVM/examples/embedding/graphics_atf/main.c \
    flashVM/src/capi/graphics*.c flashVM/src/capi/agal*.c -lm -o /tmp/fvm-atf
/tmp/fvm-atf
```

Expected: `ATF first pixel: 255 0 0 255`, then `ATF first pixel: 2 255 2 255`, then `ATF first pixel: 2 255 2 70` then `ATF first pixel: 255 189 181 102` then `ATF first pixel: 255 0 0 255` and `ATF first pixel: 255 2 2 137`. CMake also discovers embedding examples
when enabled. No compressed GPU storage or asynchronous upload.

- [Image decode](../../../doc/FVM_GRAPHICS_ATF_IMAGE_DECODE.md) borrows input only during the call, returns owned pixels under the exact cap.
- [Image info](../../../doc/FVM_GRAPHICS_ATF_IMAGE_INFO.md) copies metadata, no ownership transfer.
- [Texture create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.md) creates an owned texture in the device.
- [Image upload](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE.md) borrows the image on the owner thread; exact mip chain needs zero scratch.
- [Image destroy](../../../doc/FVM_GRAPHICS_ATF_IMAGE_DESTROY.md) releases independent CPU storage or NULL.
- [Direct upload alternative](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.md) decodes and atomically publishes in one call.
- [Read](../../../doc/FVM_GRAPHICS_TEXTURE_READ.md) copies decoded pixels into caller storage.
- [Device lifetime](../../../doc/GRAPHICS_DEVICE.md) destroys all owned resources on exit.

The tutorial is sequential for simplicity; decode can instead run on a worker
with stable input, then the host synchronizes transfer to the owner thread.
The [native tests](../../../tests/graphics_atf_image_fixture.inc) exercise POSIX workers. No guest async queue or GPU background transfer.
