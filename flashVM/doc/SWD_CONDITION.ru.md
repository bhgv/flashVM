# fvm_debug_set_source_condition

[English](SWD_CONDITION.md) · [Символы SWD](SWD_DEBUGGING.md) · [Примеры в IDE](../../ide/DEBUGGER.ru.md#список-скриптов-и-условные-точки-останова)

```c
#include "flashvm/source_debug.h"

FVM_Result fvm_debug_set_source_condition(FVM_Context *context,
    unsigned long module_id, unsigned long line,
    const char *expression, size_t size);
```

Устанавливает условную точку исходника в контексте с подходящими символами
SWD. Получите `module_id` вызовом [`fvm_debug_source_at`](../include/flashvm/source_debug.h#L38). Номер строки
начинается с единицы. Передайте заимствованное выражение UTF-8 длиной до
[`FVM_DEBUG_CONDITION_MAX`](../include/flashvm/source_debug.h#L66) байт. Нулевой размер устанавливает обычную точку.
При успехе VM хранит собственное разобранное условие.

Вызывайте функцию в потоке владельца между вызовами VM или в колбэке
остановки. При установке нет файлового ввода-вывода и вычисления условия.
Функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успехе, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверном
входе, [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) при отсутствии действий для строки и
[`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) при нехватке памяти. Ошибка сохраняет прежнюю точку.

Например, для остановки на строке 18 по `counter >= 10` передайте длину
`sizeof("counter >= 10") - 1`. Интерпретатор и JIT проверяют условие на
общей границе действия. На строке явного возврата `$return` содержит
вычисленное значение до выхода из вызова. Вызов
`fvm_debug_set_source_breakpoint(context, module_id, 18, 0)` снимает точку.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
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
