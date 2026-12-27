# fvm_debug_step_action

[Русский](DEBUG_STEP_ACTION.ru.md) · [Debugger API](DEBUG_API.md) · [Implementation](../src/jit/breakpoint.cpp)

```c
#include <flashvm/debug.h>
FVM_Result fvm_debug_step_action(FVM_Context *context);
```

Call on the context owner from a breakpoint handler or between script
calls. `context` is borrowed. With a breakpoint handler installed,
the request returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) and arms one stop before the next AVM1 action.
From a stop, the handler returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) to resume execution.
Replacing the handler clears the pending step. An invalid context or
a missing handler returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47).

The interpreter and JIT both honor this request. The paired player uses it
for `step` in `.state`. To step over a call from a stop, use
[`fvm_debug_next_action`](DEBUG_API.md#fvm_debug_next_action).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
| `fvm_debug_next_action` | function | [include/flashvm/debug.h:87](../include/flashvm/debug.h#L87) |
| `fvm_debug_step_action` | function | [include/flashvm/debug.h:81](../include/flashvm/debug.h#L81) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
