# fvm_avm2_file_load_complete

[English](FVM_AVM2_FILE_LOAD_COMPLETE.md) · [Локальная загрузка файла](AVM2_SWF10_FILE_LOAD.ru.md) · [Установка хоста](FVM_AVM1_SET_FILE_HOST_EX.ru.md)

## Синтаксис

```c
#include <flashvm/avm1_file_reference.h>
FVM_Result fvm_avm2_file_load_complete(FVM_Context *context,
    FVM_Object *receiver, unsigned long serial,
    const unsigned char *data, size_t count);
```

Завершить ожидающий локальный `FileReference.load()` с копированием бинарных данных. Доступно через библиотеку FlashVM C89 после явного включения возможности хоста, независимо от интерпретатора или JIT.

| Параметр | Значение |
|---|---|
| `context` | Живой контекст в потоке-владельце. |
| `receiver` | Закреплённый AS3 FileReference этого контекста, начавший LOAD. |
| `serial` | Ненулевой исходный идентификатор запроса текущей привязки хоста. |
| `data` | Заимствованный указатель на читаемые бинарные байты, null только при нулевом count. |
| `count` | Число байтов, равно размеру метаданных выбранного файла и не меньше последнего прогресса. |

## Возвращаемые значения и побочные эффекты

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): копирует байты в новый управляемый ByteArray, устанавливает data и закрывает serial до вызова COMPLETE. Слушатель может синхронно начать другую операцию; прежний serial не считается действующим.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): запоздалый serial или поколение хоста; нет callback и публикации данных.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный получатель, null-аргумент, нулевой serial, неверная операция, неподдерживающий хост, синхронная доставка внутри запроса, GC/завершение контекста либо несовпадающий размер. Новые данные не публикуются.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) или ошибка бюджета работы: сбой размера/выделения/бюджета до публикации. Хост может сообщить ошибку ввода/вывода для закрытия всё ещё ожидающего serial.
- Ошибка слушателя может передаваться после публикации буфера и закрытия serial. Не повторяйте завершение без проверки serial.

Буфер копируется; память хоста можно освободить после возврата. Хост закрепляет получателя и освобождает закрепление после завершения или отмены. Не вызывайте параллельно для одного контекста VM и из I/O worker. Сначала передайте данные через очередь владельца. Не отправляйте прежнее обновление COMPLETED для LOAD: в нём нет байтов, оно отклоняется. Передавайте IO_ERROR или DENIED через [fvm_avm1_file_update](FVM_AVM1_FILE_UPDATE.ru.md), если разрешённое чтение не удалось или право отозвано.

См. [тестовый хост](../tests/avm2_file_load.inc), [объявление](../include/flashvm/avm1_file_reference.h) и [реализацию](../src/avm2/library_files.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_file_update` | function | [include/flashvm/avm1_file_reference.h:123](../include/flashvm/avm1_file_reference.h#L123) |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:115](../include/flashvm/avm1_file_reference.h#L115) |
| `FVM_Context` | struct | [src/core/runtime.hpp:374](../src/core/runtime.hpp#L374) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
