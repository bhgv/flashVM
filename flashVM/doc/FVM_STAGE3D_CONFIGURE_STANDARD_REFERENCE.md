# fvm_stage3d_configure_standard_reference

[Русский](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md) · [Standard / AGAL2](GRAPHICS_AGAL2.md#guest-standard-02828)

```c
#include "flashvm/stage3d.h"
FVM_Result fvm_stage3d_configure_standard_reference(FVM_Context *context, unsigned long byte_limit);
```

Set a budget for future direct Standard requests in this VM. Call on the owner thread outside guest execution and callbacks. The required `context` remains caller-owned. Zero `byte_limit` disables the profile (default). Otherwise pass 96–256 MiB in bytes per device within the VM memory cap. Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on success or [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid context, reentry or budget, preserving the previous policy.

This switch is independent of baselineExtended. The request service checks the budget at delivery. An identical profile and budget reuse a live context. Changing the budget alone leaves live devices unchanged. Automatic restoration after loss follows the current policy. When disabled, direct requests dispatch an asynchronous error and preserve any existing context. Hardware matching never selects this CPU device.

[Stage3D](AVM2_STAGE3D_PROFILE_MATCHING.md) · [ABC](../tests/avm2_stage3d_standard.cpp) · [C++](../src/capi/stage3d_c.cpp)

0.2829 · [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.md#half) · [AGAL2](GRAPHICS_AGAL2.md#guest-half-02829)

0.2831 · [Context3D.setRenderToTexture · MRT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md#mrt)

[FP16 Standard Constrained](SWF27_SUBSET.md#limited) uses the same Standard host budget with an independent single-output profile. See the register and texture limits.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure_standard_reference` | function | [include/flashvm/stage3d.h:97](../include/flashvm/stage3d.h#L97) |
<!-- source-links:end -->
