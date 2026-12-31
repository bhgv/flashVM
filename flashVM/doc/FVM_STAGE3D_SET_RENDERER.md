# fvm_stage3d_set_renderer

[Русский](FVM_STAGE3D_SET_RENDERER.ru.md) · [Automatic rendering](STAGE3D_GLES.md) · [API index](API_INDEX.md)

The default also applies on the next [offscreen mesh draw](FVM_STAGE3D_MESH_RENDERER_INFO.md).

Select the host policy for future ordinary AUTO and matching requests. Useful for comparing a movie with the deterministic reference or running the GLES path on a software test machine.

```c
#include <flashvm/stage3d_renderer.h>
FVM_Result fvm_stage3d_set_renderer(FVM_Context *context, int policy);
```

Link flashvm. Pass a borrowed live context on its owner thread outside script, loading, GC and destruction. The function only changes a scalar. It performs no driver calls and invokes no callbacks.

| policy | Result on subsequent AUTO requests |
| --- | --- |
| [FVM_STAGE3D_AUTO](../include/flashvm/stage3d_renderer.h#L14) (0, default) | Probe an offscreen EGL context, prefer a verified hardware driver, otherwise use CPU. |
| [FVM_STAGE3D_CPU](../include/flashvm/stage3d_renderer.h#L15) (1) | Skip driver discovery. |
| [FVM_STAGE3D_ALLOW_SOFTWARE_GL](../include/flashvm/stage3d_renderer.h#L16) (2) | Also accept a working software GLES driver. Without a functioning driver, use CPU. |
| [`FVM_STAGE3D_GLES3`](../include/flashvm/stage3d_renderer.h#L17) (3) | Explicit hardware GLES; reject the request if unavailable. |

AS3 SOFTWARE forces CPU. Matching still requires hardware. Extended and ordinary Standard reference requests force CPU. With the Standard budget enabled, ALLOW_SOFTWARE_GL allows eligible diagnostic GLES draws without hardware profile matching. Changing the policy does not alter a queued request, switch an existing device immediately or trigger a new event. For an existing plane use [live switching](STAGE3D_RUNTIME_RENDERERS.md). Loss recreation retains the previous selection.

[FVM_OK](../include/flashvm/flashvm.h#L44) confirms the setting. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) indicates a null context, invalid phase or unknown policy. Failure leaves the previous choice intact. Check [renderer info](FVM_STAGE3D_RENDERER_INFO.md) after the event.

```c
FVM_Result use_reference(FVM_Context *vm)
{
    return fvm_stage3d_set_renderer(vm, FVM_STAGE3D_CPU);
}
```

[Declaration](../include/flashvm/stage3d_renderer.h) · [Implementation](../src/capi/stage3d_c.cpp) · [Queue and loss](../src/avm2/stage3d_requests.cpp) · [Model test](../tests/avm2_stage3d_models.cpp)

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
| `FVM_STAGE3D_ALLOW_SOFTWARE_GL` | macro / define | [include/flashvm/stage3d_renderer.h:16](../include/flashvm/stage3d_renderer.h#L16) |
| `FVM_STAGE3D_AUTO` | macro / define | [include/flashvm/stage3d_renderer.h:14](../include/flashvm/stage3d_renderer.h#L14) |
| `FVM_STAGE3D_CPU` | macro / define | [include/flashvm/stage3d_renderer.h:15](../include/flashvm/stage3d_renderer.h#L15) |
| `FVM_STAGE3D_GLES3` | macro / define | [include/flashvm/stage3d_renderer.h:17](../include/flashvm/stage3d_renderer.h#L17) |
| `fvm_stage3d_set_renderer` | function | [include/flashvm/stage3d_renderer.h:40](../include/flashvm/stage3d_renderer.h#L40) |
<!-- source-links:end -->
