# fvm_stage3d_get_config

[Русский](FVM_STAGE3D_GET_CONFIG.ru.md) · [Configure](FVM_STAGE3D_CONFIGURE.md) · [Architecture](AVM2_STAGE3D.md)

Read the current Stage3D host policy without creating guest objects, allocating memory, invoking code, or changing state.

## Synopsis

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_get_config(FVM_Context *context, unsigned int *count, int *alpha);
```

Library: flashvm.

## Parameters

- context: borrowed live context, with the owner/thread and lifecycle restrictions of [fvm_stage3d_configure](FVM_STAGE3D_CONFIGURE.md). May be called before SWF load.
- count: required writable unsigned int, receives zero through four admitted planes, regardless of how many devices exist.
- alpha: required separate writable int, receives 0 (opaque viewport) or 1 (source-over presentation).

The caller owns the outputs; pointers are not retained. Both values are current until the next configuration change, not handles or access permissions.

## Returns

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): both outputs written.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): null context/output, same output address or forbidden phase. Neither output changes on error.

## C90 example

```c
unsigned int count = 0;
int alpha = 0;
FVM_Result status = fvm_stage3d_get_config(context, &count, &alpha);
if (status == FVM_OK)
{
    /* EN: Inspect policy, not hardware. RU: Политика, не аппаратный GPU. */
}
```

The [native regression](../tests/avm2_stage3d_draw.cpp) checks the initial policy, upper limit and zero count. [Implementation](../src/capi/stage3d_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure` | function | [include/flashvm/stage3d.h:71](../include/flashvm/stage3d.h#L71) |
| `fvm_stage3d_get_config` | function | [include/flashvm/stage3d.h:78](../include/flashvm/stage3d.h#L78) |
<!-- source-links:end -->
