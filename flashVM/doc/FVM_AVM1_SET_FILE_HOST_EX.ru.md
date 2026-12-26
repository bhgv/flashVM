# fvm_avm1_set_file_host_ex

[English](FVM_AVM1_SET_FILE_HOST_EX.md) · [Локальная загрузка файла](AVM2_SWF10_FILE_LOAD.ru.md) · [Прежний setter](FVM_AVM1_SET_FILE_HOST.ru.md)

## Синтаксис

```c
#include <flashvm/avm1_file_reference.h>
FVM_Result fvm_avm1_set_file_host_ex(FVM_Context *context,
    FVM_AVM1FileHost callback, void *userdata, unsigned int capabilities);
```

Установить необязательный обработчик выбора и передачи файлов в живом контексте. Это дополнение C89 ABI FlashVM, реализованное на C++98. Компоновка прежних структур запроса и обновления не меняется.

| Параметр | Значение |
|---|---|
| `context` | Живой контекст; вызов в его потоке-владельце. |
| `callback` | Заимствованный обработчик файловых запросов; null отключает его. |
| `userdata` | Заимствованный непрозрачный указатель для callback; null при отключении. |
| `capabilities` | Ноль — прежнее поведение; [`FVM_AVM1_FILE_CAP_LOAD`](../include/flashvm/avm1_file_reference.h#L23) включает [`FVM_AVM1_FILE_LOAD`](../include/flashvm/avm1_file_reference.h#L18) и завершение байтами. [FVM_AVM1_FILE_CAP_SAVE](../include/flashvm/avm1_file_reference.h#L22) включает SAVE и [представление снимка](FVM_AVM2_FILE_SAVE_VIEW.ru.md). Флаги можно объединять; неизвестные флаги запрещены; ноль при отключении. |

## Результат и владение

[`FVM_OK`](../include/flashvm/flashvm.h#L44) заменяет привязку и делает прежние метки выбора и serial недействительными. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет null/недоступный контекст, активный обработчик, GC/завершение контекста, неизвестную возможность или несогласованную null-привязку. При ошибке привязка не меняется. VM не освобождает незавершённый ввод/вывод, закрепления и разрешения прежнего хоста: тот отменяет работу и очищает ресурсы. Не сохраняйте заимствованные указатели представления запроса. Закрепите получателя до доставки или отмены, доставляйте позже в потоке-владельце. Сам setter не вызывает callback или ввод/вывод.

Прежний [`fvm_avm1_set_file_host`](../include/flashvm/avm1_file_reference.h#L96) эквивалентен нулю возможностей. Хост локальной загрузки проверяет источник и метку, удерживает разрешённый файл и завершает операцию через [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.ru.md). См. [выполняемую проверку хоста](../tests/avm2_file_load.inc) и [урок AS3](../examples/actionscript/swf10_file_load/README.ru.md).

Для локальной записи проверьте источник и выбранное пользователем назначение, скопируйте снимок внутри SAVE и доставляйте события после выхода из callback. [Урок записи AS3](../examples/actionscript/swf10_file_save/README.ru.md).

[Объявление](../include/flashvm/avm1_file_reference.h) · [Реализация](../src/standard/file_reference.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_FILE_CAP_LOAD` | macro / define | [include/flashvm/avm1_file_reference.h:23](../include/flashvm/avm1_file_reference.h#L23) |
| `FVM_AVM1_FILE_CAP_SAVE` | macro / define | [include/flashvm/avm1_file_reference.h:22](../include/flashvm/avm1_file_reference.h#L22) |
| `FVM_AVM1_FILE_LOAD` | macro / define | [include/flashvm/avm1_file_reference.h:18](../include/flashvm/avm1_file_reference.h#L18) |
| `fvm_avm1_set_file_host` | function | [include/flashvm/avm1_file_reference.h:96](../include/flashvm/avm1_file_reference.h#L96) |
| `fvm_avm1_set_file_host_ex` | function | [include/flashvm/avm1_file_reference.h:107](../include/flashvm/avm1_file_reference.h#L107) |
| `FVM_AVM1FileHost` | callback typedef | [include/flashvm/avm1_file_reference.h:89](../include/flashvm/avm1_file_reference.h#L89) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
