# fvm_avm1_set_file_host

[English](FVM_AVM1_SET_FILE_HOST.md) · [AVM1](AVM1_HOST_SERVICES.ru.md)

```c
FVM_Result fvm_avm1_set_file_host(FVM_Context *context, FVM_AVM1FileHost callback, void *userdata);
```

Назначает обработчик выбора и передачи из потока-владельца активного контекста. FlashVM заимствует callback и userdata. Два нулевых указателя отключают обработчик. Данные запроса и объект получателя заимствуются на время вызова. Скопируйте нужные данные и закрепите получателя будущих обновлений. Замена делает номера и метки прежнего обработчика устаревшими. Прежний хост освобождает свои ресурсы и удержания.

Возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) при успехе и [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при недоступном контексте, неполной паре callback и userdata или активном запросе к хосту.

[C ABI](../include/flashvm/avm1_file_reference.h) · [Source / Исходник](../src/standard/file_reference.cpp)

Прежняя функция устанавливает нулевые возможности; для локальной загрузки AS3 используйте [fvm_avm1_set_file_host_ex](FVM_AVM1_SET_FILE_HOST_EX.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_file_host` | function | [include/flashvm/avm1_file_reference.h:93](../include/flashvm/avm1_file_reference.h#L93) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:102](../include/flashvm/avm1_file_reference.h#L102) |
| `FVM_AVM1FileHost` | callback typedef | [include/flashvm/avm1_file_reference.h:86](../include/flashvm/avm1_file_reference.h#L86) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
