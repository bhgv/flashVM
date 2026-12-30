# fvm_runtime_copy_bytes

[English](FVM_RUNTIME_COPY_BYTES.md) · [Устройство](COMPUTE_ACCELERATION.ru.md)

```c
#include "flashvm/acceleration.h"
FVM_Result fvm_runtime_copy_bytes(const FVM_Runtime *runtime, void *destination,
    const void *source, size_t size);
```

Синхронно переместить size байтов с семантикой memmove. runtime —
заимствованная живая среда; destination и source указывают на доступные
буферы владельца длиной не менее size, стабильные до возврата. При нуле
допустимы оба null. [FVM_OK](../include/flashvm/flashvm.h#L44) — все байты перенесены либо no-op;
[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при null среды либо null буфере с ненулевым размером,
назначение при ошибке не меняется. Без изменения VM; может вызываться доверенный допущенный DMA callback. Нет асинхронного владения; вызывающий синхронизирует доступ
к буферам и уничтожение среды. Выбор CPU/libc при запуске; перекрытие
всегда через libc. Для большого непересекающегося диапазона возможен синхронный [DMA-провайдер хоста](COMPUTE_PROVIDER.ru.md); при отказе CPU повторяет всю копию.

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
| `fvm_runtime_copy_bytes` | function | [include/flashvm/acceleration.h:44](../include/flashvm/acceleration.h#L44) |
<!-- source-links:end -->
