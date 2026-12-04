# Read a Camera.setMode request

[Русский](FVM_AVM1_CAMERA_TAKE_MODE.ru.md) · [Camera integration](AVM1_CAMERA.md)

```c
#include <flashvm/avm1_camera.h>

FVM_Result fvm_avm1_camera_take_mode(FVM_Context *context, FVM_AVM1CameraMode *out);
```

Call the function between callbacks on the owner thread of a live `context`.
Set `out->struct_size` to `sizeof(FVM_AVM1CameraMode)` before calling.
On [`FVM_OK`](../include/flashvm/flashvm.h#L44), the result contains the last requested width and height in
pixels, the requested frames per second, and `favor_area`. A nonzero
`favor_area` asks the capture provider to favor geometry. The VM coalesces
requests until the host takes one. It admits dimensions from 1 to 2880 pixels
and rates from 1 to 240 frames per second. The host chooses a native mode.

[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means that no current camera has a pending request.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) means that the context, call site or output size is
invalid. A failure leaves `out` unchanged. The function allocates no storage
and neither invokes script nor opens a device. Revoking or replacing the
source discards its pending request.

The Linux player reads this request before dequeuing a new frame and
negotiates the mode on the already opened descriptor. The next delivered
frame reports the driver's resulting dimensions through `Camera.width`
and `Camera.height`. [Linux consumer](../frontend/linux/camera.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_take_mode` | function | [include/flashvm/avm1_camera.h:52](../include/flashvm/avm1_camera.h#L52) |
| `FVM_AVM1CameraMode` | struct | [include/flashvm/avm1_camera.h:18](../include/flashvm/avm1_camera.h#L18) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
