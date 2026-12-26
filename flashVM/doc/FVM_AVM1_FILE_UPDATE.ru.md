# fvm_avm1_file_update

[English](FVM_AVM1_FILE_UPDATE.md) · [AVM1](AVM1_HOST_SERVICES.ru.md)

```c
FVM_Result fvm_avm1_file_update(FVM_Context *context, FVM_Object *file, unsigned long serial, const FVM_AVM1FileUpdate *update);
```

Доставляет событие выбора или передачи в потоке-владельце после возврата из обработчика запроса. Передайте закреплённый FileReference, его ненулевой serial и заимствованное событие. Диалог возвращает разрешённую пользователем непрозрачную метку и имя файла через SELECTED. Для передачи используйте OPENED, PROGRESS и COMPLETED. Для отказа или остановки используйте HTTP_ERROR, IO_ERROR, DENIED либо CANCELLED. Обработчик итогового события может начать другой запрос.

Возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) для устаревшего serial и [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при ошибочных данных или доставке внутри обработчика хоста. Иначе результат соответствует доставке события. Хост снимает удержание, когда оно больше не требуется.

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference.cpp)

Для LOAD прогресс передаёт точный размер выбранного файла. COMPLETED без байтов и HTTP_ERROR отклоняются; используйте [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.ru.md) для успеха, IO_ERROR или DENIED для отказа.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_update` | function | [include/flashvm/avm1_file_reference.h:144](../include/flashvm/avm1_file_reference.h#L144) |
| `FVM_AVM1FileUpdate` | struct | [include/flashvm/avm1_file_reference.h:56](../include/flashvm/avm1_file_reference.h#L56) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
