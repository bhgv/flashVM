# fvm_avm1_set_shared_object_storage

[English](FVM_AVM1_SET_SHARED_OBJECT_STORAGE.md) · [Локальный SharedObject](AVM1_SHARED_OBJECT.ru.md)

Назначает хранилище для локальных файлов SharedObject. Подключите
`flashvm/avm1_shared_object.h` и библиотеку FlashVM. Хранилище передаёт
полные файлы SOL как массивы байтов. AVM1 открывает записи AMF0. AS3
также читает AMF3 и выбирает формат записи через `SharedObject.objectEncoding`.

Эта функция выбирает прежнюю нумерацию ссылок FlashVM для AMF0. Для файлов с известной
нумерацией Adobe вызовите [fvm_avm1_set_shared_object_storage_ex](FVM_AVM1_SET_SHARED_OBJECT_STORAGE_EX.ru.md).

```c
FVM_Result fvm_avm1_set_shared_object_storage(FVM_Context *context,
                                              FVM_AVM1SharedObjectStorage storage,
                                              void *userdata);
```

`context` — живой контекст в потоке-владельце. Назначьте `storage` до
того, как скрипты откроют локальные объекты. Обработчик получает
заимствованную [`FVM_AVM1SharedObjectRequest`](../include/flashvm/avm1_shared_object.h#L28) и `userdata`. `struct_size`
задаёт размер нативной структуры. `key` и `key_size` обозначают запись
непрозрачными байтами. Кодируйте ключ перед использованием в имени файла.

| Операция | Результат и поля |
| --- | --- |
| [`FVM_AVM1_SHARED_READ`](../include/flashvm/avm1_shared_object.h#L13) | Для отсутствующей записи верните [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). При успехе передайте полную запись SOL в `receive` с `receive_userdata` и верните результат вызова. Получатель копирует байты. |
| [`FVM_AVM1_SHARED_WRITE`](../include/flashvm/avm1_shared_object.h#L14) | Атомарно замените файл заимствованными `bytes` длиной `size`. `reserve` задаёт минимальный объём доступного места в байтах. После успешной замены верните [`FVM_OK`](../include/flashvm/flashvm.h#L44). |
| [`FVM_AVM1_SHARED_REMOVE`](../include/flashvm/avm1_shared_object.h#L15) | Удалите запись. Верните [`FVM_OK`](../include/flashvm/flashvm.h#L44) при удалении или [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49), если записи уже нет. |

Предел размера буфера — [`FVM_AVM1_SHARED_MAX_BYTES`](../include/flashvm/avm1_shared_object.h#L16). Обработчик вызывается
синхронно в потоке-владельце. Это относится и к сохранению изменённой записи
при уничтожении контекста. Выполняйте его независимо от исполнения VM и
держите `userdata` до уничтожения. VM копирует данные из буфера поставщика.
Два нулевых аргумента оставляют объекты только в сеансе.

Регистрация возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44) или [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) для неверного
контекста, `userdata` без обработчика или контекста с открытыми записями
SharedObject. При последующем отказе хранилища `flush()` возвращает false
либо запись не открывается. Настольный поставщик показывает запись во
временный SOL и замену прежнего файла после его закрытия.

[Объявление](../include/flashvm/avm1_shared_object.h) · [Настольный поставщик](../frontend/common/local_shared.c)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_shared_object_storage` | function | [include/flashvm/avm1_shared_object.h:53](../include/flashvm/avm1_shared_object.h#L53) |
| `fvm_avm1_set_shared_object_storage_ex` | function | [include/flashvm/avm1_shared_object.h:60](../include/flashvm/avm1_shared_object.h#L60) |
| `FVM_AVM1_SHARED_MAX_BYTES` | macro / define | [include/flashvm/avm1_shared_object.h:16](../include/flashvm/avm1_shared_object.h#L16) |
| `FVM_AVM1_SHARED_READ` | macro / define | [include/flashvm/avm1_shared_object.h:13](../include/flashvm/avm1_shared_object.h#L13) |
| `FVM_AVM1_SHARED_REMOVE` | macro / define | [include/flashvm/avm1_shared_object.h:15](../include/flashvm/avm1_shared_object.h#L15) |
| `FVM_AVM1_SHARED_WRITE` | macro / define | [include/flashvm/avm1_shared_object.h:14](../include/flashvm/avm1_shared_object.h#L14) |
| `FVM_AVM1SharedObjectRequest` | struct | [include/flashvm/avm1_shared_object.h:28](../include/flashvm/avm1_shared_object.h#L28) |
| `FVM_AVM1SharedObjectStorage` | callback typedef | [include/flashvm/avm1_shared_object.h:46](../include/flashvm/avm1_shared_object.h#L46) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
