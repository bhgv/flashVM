# fvm_avm2_file_save_view

[English](FVM_AVM2_FILE_SAVE_VIEW.md) · [FileReference.save](AVM2_FILE_REFERENCE_SAVE.ru.md) · [Установка файлового хоста](FVM_AVM1_SET_FILE_HOST_EX.ru.md)

## Синтаксис

```c
#include <flashvm/avm1_file_reference.h>
FVM_Result fvm_avm2_file_save_view(FVM_Context *context, FVM_Object *receiver,
    unsigned long serial, const unsigned char **data, size_t *count);
```

Дополняющий C89 ABI (реализация C++98). Структуры запроса и ответа не изменены.

| Параметр | Значение |
|---|---|
| context | Живой контекст владельца, вызов в его потоке внутри callback SAVE. |
| receiver | Заимствованный получатель FileReference именно этого запроса. |
| serial | Ненулевой номер запроса. |
| data | Обязательный выход: заимствованный указатель на байты только для чтения. |
| count | Обязательный выход: точный размер в байтах, не длина строки. |

[FVM_OK](../include/flashvm/flashvm.h#L44) выдаёт снимок (null/0 при пустом вводе). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — null в аргументах, нулевой serial, разрушение или сборка мусора. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — другой получатель/serial, отсутствие возможности или вызов вне синхронного окна. Предоставленные выходы очищаются при ошибке. Нет блокировок, выделения памяти, входа в скрипт или обращения к файловой системе.

Скопируйте снимок до возврата [FVM_OK](../include/flashvm/flashvm.h#L44) из callback. Не сохраняйте указатель: его срок жизни заканчивается даже при отказе. Закрепите получателя до завершения или отмены; доставляйте события только после выхода из callback. SAVE передаёт selection=0 без URL; имя — только предлагаемое имя файла. Назначение принадлежит хосту, не VM. В SELECT передайте ненулевую метку хоста (не сохраняется как разрешение будущего чтения), имя и точный размер снимка. OPEN следует после SELECT; total в PROGRESS совпадает с размером, received не уменьшается. COMPLETE требует received=total=размер. HTTP_ERROR недопустим. Автоматической записи или браузера нет.

[Объявление](../include/flashvm/avm1_file_reference.h) · [Реализация](../src/standard/file_reference.cpp) · [Нативный тестовый хост](../tests/avm2_file_save.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_file_save_view` | function | [include/flashvm/avm1_file_reference.h:122](../include/flashvm/avm1_file_reference.h#L122) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
