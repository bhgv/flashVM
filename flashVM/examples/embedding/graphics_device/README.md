# Native graphics device: your first pixel

[Русский](README.ru.md) · [Architecture and API](../../../doc/GRAPHICS_DEVICE.md).

From the CMake 3.10 build directory with examples enabled:

```sh
cmake --build . --target flashvm_examples_embedding_graphics_device_main
./flashvm_examples_embedding_graphics_device_main
```

Expected:

```text
pipeline viewport 4 x 3
RGBA 18 52 86 255
lost: all payload released
```

[main.c](main.c) initializes the default logical budget, chooses CPU so
no GPU or window is needed, and configures two 4 by 3 surfaces. The command batch initializes three exact-size records CLEAR, PRESENT and FINISH. CLEAR writes back; PRESENT copies it to front and FINISH synchronizes. It checks all three completed. Readback copies exactly 48
packed bytes to the caller's stack. The first pixel has the chosen color.
Explicit loss releases both surfaces, info observes zero payload, restore
leaves an empty context, and destroy reclaims the device on both success
and failure paths. Every status is checked. For actual rendering and
shader/pipeline work, see the remaining R12–R18 roadmap.

The example also sets [pipeline state](../../../doc/FVM_GRAPHICS_DEVICE_SET_PIPELINE.md) and checks the admitted viewport. This is state only: no triangle drawing or depth, and clear still covers the entire surface.
