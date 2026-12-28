# fvm_graphics_device_reference_samples

[Русский](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.ru.md) · [Concept](GRAPHICS_MULTISAMPLE.md)

```c
#include <flashvm/graphics_multisample.h>
unsigned int fvm_graphics_device_reference_samples(const FVM_GraphicsDevice *device);
```

Query the count of samples per pixel in the current drawing target of the
borrowed `device`. Returns 0 (null, lost, unconfigured), 1 (single-sample
backbuffer or texture scope), 2 or 4 (native CPU multisample backbuffer).
Use the count times width×height×4 when reading a supported D24S8 attachment;
resolved color readback stays four bytes per pixel. No callbacks, allocation
or ownership transfer; synchronous owner thread. Does not select a target.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:39](../include/flashvm/graphics_multisample.h#L39) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:53](../src/capi/graphics_device_internal.h#L53) |
<!-- source-links:end -->
