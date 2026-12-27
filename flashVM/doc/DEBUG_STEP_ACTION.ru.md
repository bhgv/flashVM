# fvm_debug_step_action

[English](DEBUG_STEP_ACTION.md) · [API отладчика](DEBUG_API.ru.md) · [Реализация](../src/jit/breakpoint.cpp)

```c
#include <flashvm/debug.h>
FVM_Result fvm_debug_step_action(FVM_Context *context);
```

Вызывайте в потоке владельца контекста из обработчика остановки или между
вызовами скрипта. `context` заимствуется. При установленном обработчике
функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) и ставит одну остановку перед следующим
действием AVM1. Для продолжения выполнения обработчик возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44).
Замена обработчика сбрасывает ожидающий шаг. Если контекст недопустим
или обработчик отсутствует, функция возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47).

Шаг выполняется в интерпретаторе и JIT. Парный плеер использует этот
вызов для команды `step` в `.state`. Чтобы из остановки сделать шаг
через вызов, используйте [`fvm_debug_next_action`](DEBUG_API.ru.md#fvm_debug_next_action).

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
