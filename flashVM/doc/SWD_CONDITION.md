# fvm_debug_set_source_condition

[Русский](SWD_CONDITION.ru.md) · [SWD symbols](SWD_DEBUGGING.md) · [IDE examples](../../ide/DEBUGGER.md#scripts-and-conditional-breakpoints)

```c
#include "flashvm/source_debug.h"

FVM_Result fvm_debug_set_source_condition(FVM_Context *context,
    unsigned long module_id, unsigned long line,
    const char *expression, size_t size);
```

Install a conditional source breakpoint on a context with matching SWD
symbols. Get `module_id` from [`fvm_debug_source_at`](../include/flashvm/source_debug.h#L38). Line numbers start
at one. Pass a borrowed counted UTF-8 expression of up to
[`FVM_DEBUG_CONDITION_MAX`](../include/flashvm/source_debug.h#L66) bytes. A zero size installs an ordinary
breakpoint. The runtime keeps its own parsed condition on success.

Call this function on the context owner between VM calls or while stopped in
its breakpoint callback. It performs no file I/O and does not evaluate the
expression while installing it. Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) for an installed point,
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid input, [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) for a source line
without mapped actions and [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) if allocation fails. A
failed install preserves any existing point.

For example, set line 18 to stop when `counter >= 10`. Pass
`sizeof("counter >= 10") - 1` for the size. Source conditions use the same
rooted action boundary in the interpreter and JIT. On an explicit return
line, use `$return` to test the computed value before the invocation exits.
Clear the point with `fvm_debug_set_source_breakpoint(context, module_id, 18, 0)`.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_DEBUG_CONDITION_MAX` | macro / define | [include/flashvm/source_debug.h:66](../include/flashvm/source_debug.h#L66) |
| `fvm_debug_set_source_breakpoint` | function | [include/flashvm/source_debug.h:58](../include/flashvm/source_debug.h#L58) |
| `fvm_debug_set_source_condition` | function | [include/flashvm/source_debug.h:83](../include/flashvm/source_debug.h#L83) |
| `fvm_debug_source_at` | function | [include/flashvm/source_debug.h:38](../include/flashvm/source_debug.h#L38) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
