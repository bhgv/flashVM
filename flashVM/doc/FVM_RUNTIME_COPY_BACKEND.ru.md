# fvm_runtime_copy_backend

[English](FVM_RUNTIME_COPY_BACKEND.md) · [Устройство](COMPUTE_ACCELERATION.ru.md)

```c
#include "flashvm/acceleration.h"
FVM_Result fvm_runtime_copy_backend(const FVM_Runtime *runtime, unsigned int *backend);
```

Прочитать неизменный выбор явного SIMD-копирования. PORTABLE означает libc, которая сама может быть векторной; это не утверждение об отсутствии расширений CPU.

runtime — заимствованная живая среда; backend — ненулевой выходной указатель на unsigned int владельца. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает код (0–3); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при null, результат не меняется. Нет выделения, callback, изменения контекста/GC или блокировки. Допустимо параллельно с контекстами до уничтожения среды.

[Source declaration](../include/flashvm/acceleration.h) · [Example](../examples/embedding/compute_acceleration/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Runtime` | struct | [src/core/runtime.hpp:288](../src/core/runtime.hpp#L288) |
| `fvm_runtime_copy_backend` | function | [include/flashvm/acceleration.h:33](../include/flashvm/acceleration.h#L33) |
<!-- source-links:end -->
