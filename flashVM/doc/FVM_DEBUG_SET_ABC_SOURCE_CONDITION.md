# fvm_debug_set_abc_source_condition

[Русский](FVM_DEBUG_SET_ABC_SOURCE_CONDITION.ru.md) · [ABC debugger](AVM2_SOURCE_DEBUG.md)

Set a conditional ABC breakpoint at an exact source path and line. Use the
FlashVM library and include `flashvm/source_debug.h`.

```c
FVM_Result fvm_debug_set_abc_source_condition(
    FVM_Context *context, const char *path, unsigned long line,
    const char *expression, size_t size);
```

- `context` is the VM whose owner installs the point. Call between VM
  invocations or from an acknowledged debugger stop.
- `path` is the NUL-terminated spelling in the ABC `debugfile` record.
  `line` is the one-based source line.
- `expression` is a counted condition of up to 256 bytes. `size` excludes
  any terminator. Size zero installs an ordinary line point.

The VM copies the path and parsed condition. A point may be installed before
loading the film. Clear it by calling [`fvm_debug_set_abc_source_breakpoint`](../include/flashvm/source_debug.h#L63)
with the same path and line and `enabled` set to zero.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means the point was installed. An invalid context, path, line,
length or expression returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Allocation failure
returns [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). A failed replacement preserves the previous
point.

## Expressions

Use names from the current ABC frame, `this`, decimal numbers, quoted
strings, Booleans, `null` and `undefined`. A data path can include
`.property` and `[index]` with a decimal index. Comparisons are `==`,
`!=`, `<`, `<=`, `>` and `>=`. Use `!`, `&&`, `||` and
parentheses to combine tests. Comparisons preserve types. Ordering requires
numbers. The evaluator reads existing data without running script, calling
accessors or converting operands. For an authored ABC object, this includes
public declared fields with directly stored values. Fields backed by live
cells are unavailable. An unavailable operand can prevent a match.

`doubled == 12 && input == 6 && this.debugGuard == 7` is evaluated at the marked line before its
instructions run. `$return == 12 && input == 6` is evaluated on a return
opcode mapped to that line. The value in `$return` has the method's
declared result type. Step and Pause are independent of the condition.
Both execution modes use the same matcher.

[Declaration](../include/flashvm/source_debug.h) · [Point matching](../src/jit/breakpoint.cpp) ·
[Conditional line and return regression](../tests/avm2_source_debug.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:368](../src/core/runtime.hpp#L368) |
| `fvm_debug_set_abc_source_breakpoint` | function | [include/flashvm/source_debug.h:63](../include/flashvm/source_debug.h#L63) |
| `fvm_debug_set_abc_source_condition` | function | [include/flashvm/source_debug.h:75](../include/flashvm/source_debug.h#L75) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
