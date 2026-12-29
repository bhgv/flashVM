# fvm_graphics_device_set_blend_factors

[Русский](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md) · [Pipeline state](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md) · [Stage3D](AVM2_CONTEXT3D_PIPELINE.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_blend_factors(FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactor source, FVM_GraphicsBlendFactor destination);
```

Set independent source and destination multipliers for subsequent common-reference
draws. Both arguments must be one of the ten named values of [`FVM_GraphicsBlendFactor`](../include/flashvm/graphics_device.h#L292):
[`FVM_GRAPHICS_FACTOR_ZERO`](../include/flashvm/graphics_device.h#L294), [`FVM_GRAPHICS_FACTOR_ONE`](../include/flashvm/graphics_device.h#L295), source/destination color,
source/destination alpha, or their one-minus variants. RGB and alpha all use
the same two selectors; there is no separate alpha equation. All 100 pairs
are admitted by FlashVM's reference path.

The result is the sum of multiplied source and original destination components.
The normalized source is clamped before blending, destination is RGBA8, and
the sum is clamped and rounded to RGBA8 before applying the color write mask.
This is not the previous straight-alpha SOURCE_OVER composition. ONE/ZERO
matches replacement. Floating-point ties near a half-byte may differ by one
from other renderers. No Adobe or GPU equivalence claim.

The device is borrowed, must be live and configured, and the caller must use
the owner thread. No allocation, surface mutation, present, retained arguments
or provider ABI layout change. [`FVM_OK`](../include/flashvm/flashvm.h#L44) publishes the accepted state,
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid arguments, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) rejects a
non-reference provider, and other device or provider errors propagate. Failed
calls retain the old state. The accepted [`FVM_GraphicsPipelineState`](../include/flashvm/graphics_device.h#L334) encodes
the pair as [`FVM_GRAPHICS_BLEND_FACTORS_BASE`](../include/flashvm/graphics_device.h#L313) + source * [`FVM_GRAPHICS_FACTOR_COUNT`](../include/flashvm/graphics_device.h#L306)
+ destination; the same code can be restored by set_pipeline. The provider
callback receives legacy REPLACE because the common reference draw alone
performs the factor arithmetic. Other edits retain the pair, while successful
surface reconfiguration or context loss invalidates it and defaults to replacement.

Reference: [AIR Context3DBlendFactor](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DBlendFactor.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_BLEND_FACTORS_BASE` | enum constant | [include/flashvm/graphics_device.h:313](../include/flashvm/graphics_device.h#L313) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_device.h:412](../include/flashvm/graphics_device.h#L412) |
| `FVM_GRAPHICS_FACTOR_COUNT` | macro / define | [include/flashvm/graphics_device.h:306](../include/flashvm/graphics_device.h#L306) |
| `FVM_GRAPHICS_FACTOR_ONE` | enum constant | [include/flashvm/graphics_device.h:295](../include/flashvm/graphics_device.h#L295) |
| `FVM_GRAPHICS_FACTOR_ZERO` | enum constant | [include/flashvm/graphics_device.h:294](../include/flashvm/graphics_device.h#L294) |
| `FVM_GraphicsBlendFactor` | enum | [include/flashvm/graphics_device.h:292](../include/flashvm/graphics_device.h#L292) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:334](../include/flashvm/graphics_device.h#L334) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
