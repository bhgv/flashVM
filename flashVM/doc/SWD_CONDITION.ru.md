# fvm_debug_set_source_condition

[English](SWD_CONDITION.md) · [Символы SWD](SWD_DEBUGGING.md) · [Примеры в IDE](../../ide/DEBUGGER.ru.md#список-скриптов-и-условные-точки-останова)

```c
#include "flashvm/source_debug.h"

FVM_Result fvm_debug_set_source_condition(FVM_Context *context,
    unsigned long module_id, unsigned long line,
    const char *expression, size_t size);
```

Устанавливает условную точку исходника в контексте с подходящими символами
SWD. Получите `module_id` вызовом `fvm_debug_source_at`. Номер строки
начинается с единицы. Передайте заимствованное выражение UTF-8 длиной до
`FVM_DEBUG_CONDITION_MAX` байт. Нулевой размер устанавливает обычную точку.
При успехе VM хранит собственное разобранное условие.

Вызывайте функцию в потоке владельца между вызовами VM или в колбэке
остановки. При установке нет файлового ввода-вывода и вычисления условия.
Функция возвращает `FVM_OK` при успехе, `FVM_INVALID_ARGUMENT` при неверном
входе, `FVM_NOT_FOUND` при отсутствии действий для строки и
`FVM_OUT_OF_MEMORY` при нехватке памяти. Ошибка сохраняет прежнюю точку.

Например, для остановки на строке 18 по `counter >= 10` передайте длину
`sizeof("counter >= 10") - 1`. Интерпретатор и JIT проверяют условие на
общей границе действия. На строке явного возврата `$return` содержит
вычисленное значение до выхода из вызова. Вызов
`fvm_debug_set_source_breakpoint(context, module_id, 18, 0)` снимает точку.
