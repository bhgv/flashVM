# fvm_debug_set_source_condition

[Русский](SWD_CONDITION.ru.md) · [SWD symbols](SWD_DEBUGGING.md) · [IDE examples](../../ide/DEBUGGER.md#scripts-and-conditional-breakpoints)

```c
#include "flashvm/source_debug.h"

FVM_Result fvm_debug_set_source_condition(FVM_Context *context,
    unsigned long module_id, unsigned long line,
    const char *expression, size_t size);
```

Install a conditional source breakpoint on a context with matching SWD
symbols. Get `module_id` from `fvm_debug_source_at`. Line numbers start
at one. Pass a borrowed counted UTF-8 expression of up to
`FVM_DEBUG_CONDITION_MAX` bytes. A zero size installs an ordinary
breakpoint. The runtime keeps its own parsed condition on success.

Call this function on the context owner between VM calls or while stopped in
its breakpoint callback. It performs no file I/O and does not evaluate the
expression while installing it. Returns `FVM_OK` for an installed point,
`FVM_INVALID_ARGUMENT` for invalid input, `FVM_NOT_FOUND` for a source line
without mapped actions and `FVM_OUT_OF_MEMORY` if allocation fails. A
failed install preserves any existing point.

For example, set line 18 to stop when `counter >= 10`. Pass
`sizeof("counter >= 10") - 1` for the size. Source conditions use the same
rooted action boundary in the interpreter and JIT. On an explicit return
line, use `$return` to test the computed value before the invocation exits.
Clear the point with `fvm_debug_set_source_breakpoint(context, module_id, 18, 0)`.
