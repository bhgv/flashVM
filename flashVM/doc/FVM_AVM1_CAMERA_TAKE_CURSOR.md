# Read a Camera.setCursor request

[Русский](FVM_AVM1_CAMERA_TAKE_CURSOR.ru.md) · [Camera integration](AVM1_CAMERA.md)

```c
#include <flashvm/avm1_camera.h>

FVM_Result fvm_avm1_camera_take_cursor(FVM_Context *context, int *visible);
```

Call on the owner thread of a live `context` between callbacks. On
[`FVM_OK`](../include/flashvm/flashvm.h#L44), the function writes 0 to hide or 1 to include the cursor and
clears the pending request. It returns the latest preference for the
currently granted camera. Replacing or revoking the source discards
its request.

[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means there is no pending request. A null output,
an invalid context, or a call from inside a callback yields
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Either failure leaves the output untouched.
The host owns the output storage. The call allocates no storage, runs
no script and changes no device state. Apply the result to future
frames if the capture provider supports a cursor in its output.
[Declaration](../include/flashvm/avm1_camera.h)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_camera_take_cursor` | function | [include/flashvm/avm1_camera.h:61](../include/flashvm/avm1_camera.h#L61) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
