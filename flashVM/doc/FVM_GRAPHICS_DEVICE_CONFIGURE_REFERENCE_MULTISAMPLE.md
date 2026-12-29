# fvm_graphics_device_configure_reference_multisample

[Русский](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.ru.md) · [Concept](GRAPHICS_MULTISAMPLE.md)

```c
#include <flashvm/graphics_multisample.h>
FVM_Result fvm_graphics_device_configure_reference_multisample(
    FVM_GraphicsDevice *device, unsigned int width, unsigned int height,
    unsigned int samples, int with_depth);
```

Configure one backbuffer with supported sample count: 1, 2, 4 or 8.
`device` is a live owner-thread device, `width` and `height` are positive
up to [FVM_GRAPHICS_DEVICE_MAX_DIM](../include/flashvm/graphics_device.h#L14), `samples` is one of
[FVM_GRAPHICS_REFERENCE_SAMPLE_1](../include/flashvm/graphics_multisample.h#L11), [FVM_GRAPHICS_REFERENCE_SAMPLE_2](../include/flashvm/graphics_multisample.h#L12),
[FVM_GRAPHICS_REFERENCE_SAMPLE_4](../include/flashvm/graphics_multisample.h#L13), [FVM_GRAPHICS_REFERENCE_SAMPLE_8](../include/flashvm/graphics_multisample.h#L14), and `with_depth` is exactly 0 or 1.

The CPU reference allocates zeroed color samples (if multisample), initializes
D24S8 to depth=1 and stencil=0, retains the ordinary front/back pair and
charges all arrays to the same limit. On success it discards the previous
target/attachment and resets pipeline/stencil state, preserving buffer and
program tokens. Count 1 has the same behavior as ordinary or depth configure.

Returns [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad device/parameters, [FVM_ERROR](../include/flashvm/flashvm.h#L45)
for lost device, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) for budget or allocation, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48)
for multisampling outside the built-in CPU provider or absent depth support.
The previous configuration, active target and samples survive failure.
No caller allocation, no ownership transfer, no asynchronous work. Call
on the device's owner thread; callbacks may not re-enter.

[Tutorial](../examples/embedding/graphics_multisample/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:31](../include/flashvm/graphics_multisample.h#L31) |
| `FVM_GRAPHICS_DEVICE_MAX_DIM` | macro / define | [include/flashvm/graphics_device.h:14](../include/flashvm/graphics_device.h#L14) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_1` | macro / define | [include/flashvm/graphics_multisample.h:11](../include/flashvm/graphics_multisample.h#L11) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_2` | macro / define | [include/flashvm/graphics_multisample.h:12](../include/flashvm/graphics_multisample.h#L12) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_4` | macro / define | [include/flashvm/graphics_multisample.h:13](../include/flashvm/graphics_multisample.h#L13) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_8` | macro / define | [include/flashvm/graphics_multisample.h:14](../include/flashvm/graphics_multisample.h#L14) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
