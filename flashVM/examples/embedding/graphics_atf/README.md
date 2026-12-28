# Decode an ATF texture on the CPU

[Русский](README.ru.md) · [ATF format](../../../doc/GRAPHICS_ATF.md) · [Source](main.c)

The source embeds six original assets: red DXT1, opaque green ETC1, dual ETC1 green with alpha 70 and PVRTC1 with straight alpha, raw v3 red with an additional ETC2 slot, and raw v3 ETC2/EAC red with alpha 137. Probe the data, create
the exact CPU texture, upload all mip data atomically, read the first pixel
and clean up the device. No GPU or installed ATF converter.

From repository root, using GCC and the standard math library:

```sh
gcc -std=c90 -IflashVM/include flashVM/examples/embedding/graphics_atf/main.c \
    flashVM/src/capi/graphics*.c flashVM/src/capi/agal*.c -lm -o /tmp/fvm-atf
/tmp/fvm-atf
```

Expected: `ATF first pixel: 255 0 0 255`, then `ATF first pixel: 2 255 2 255`, then `ATF first pixel: 2 255 2 70` then `ATF first pixel: 255 189 181 102` then `ATF first pixel: 255 0 0 255` and `ATF first pixel: 255 2 2 137`. CMake also discovers embedding examples
when enabled. No compressed GPU storage or asynchronous upload.

- [Probe](../../../doc/FVM_GRAPHICS_ATF_PROBE.md) borrows input, validates the prefix.
- [Texture create](../../../doc/FVM_GRAPHICS_TEXTURE_CREATE.md) creates an owned texture in the device.
- [ATF upload](../../../doc/FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.md) borrows input, limits scratch and commits atomically.
- [Read](../../../doc/FVM_GRAPHICS_TEXTURE_READ.md) copies decoded pixels into caller storage.
- [Device lifetime](../../../doc/GRAPHICS_DEVICE.md) destroys all owned resources on exit.
