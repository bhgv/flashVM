# fvm_avm1_set_shared_object_storage_ex

[English](FVM_AVM1_SET_SHARED_OBJECT_STORAGE_EX.md) · [Локальный SharedObject](AVM1_SHARED_OBJECT.ru.md)

Назначает локальное хранилище SharedObject и выбирает нумерацию ссылок для
всех файлов SOL с AMF0 этого хранилища. Вызывайте функцию в потоке-владельце
до первого открытия локального объекта из скрипта.

```c
FVM_Result fvm_avm1_set_shared_object_storage_ex(FVM_Context *context,
    FVM_AVM1SharedObjectStorage storage, void *userdata, unsigned int format);
```

| Формат | Нумерация ссылок |
| --- | --- |
| [`FVM_AVM1_SHARED_SOL_FLASHVM`](../include/flashvm/avm1_shared_object.h#L17) | Первый вложенный объект или массив имеет индекс ноль. Документы XML кодируются независимо. Это формат исходной функции регистрации. |
| [`FVM_AVM1_SHARED_SOL_ADOBE`](../include/flashvm/avm1_shared_object.h#L18) | Нулевой индекс зарезервирован для объекта `data`. Вложенные объекты, массивы и документы XML занимают следующие индексы. Даты кодируются независимо. Поля со ссылкой на `data` записываются с маркером неподдерживаемого значения и восстанавливаются как undefined. |

Передайте действующий `context`. Для `storage` и `userdata` действуют правила
синхронного вызова, заимствования буферов и времени жизни из
[fvm_avm1_set_shared_object_storage](FVM_AVM1_SET_SHARED_OBJECT_STORAGE.ru.md).
Два нулевых указателя оставляют данные на время сеанса. При успешной
регистрации функция возвращает [`FVM_OK`](../include/flashvm/flashvm.h#L44). Для неизвестного формата и
недопустимых аргументов исходной функции она возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47).

Оба формата используют одинаковый заголовок TCSO. Некоторые корректные файлы
с одинаковыми байтами задают разные ссылки. Определяйте формат по происхождению
хранилища и применяйте его при чтении, записи и сохранении при закрытии контекста.

[C ABI](../include/flashvm/avm1_shared_object.h) · [Регистрация](../src/standard/shared/shared_storage.cpp) · [Проверка плеера](../frontend/tests/shared_object_storage.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_set_shared_object_storage` | function | [include/flashvm/avm1_shared_object.h:53](../include/flashvm/avm1_shared_object.h#L53) |
| `fvm_avm1_set_shared_object_storage_ex` | function | [include/flashvm/avm1_shared_object.h:60](../include/flashvm/avm1_shared_object.h#L60) |
| `FVM_AVM1_SHARED_SOL_ADOBE` | macro / define | [include/flashvm/avm1_shared_object.h:18](../include/flashvm/avm1_shared_object.h#L18) |
| `FVM_AVM1_SHARED_SOL_FLASHVM` | macro / define | [include/flashvm/avm1_shared_object.h:17](../include/flashvm/avm1_shared_object.h#L17) |
| `FVM_AVM1SharedObjectStorage` | callback typedef | [include/flashvm/avm1_shared_object.h:46](../include/flashvm/avm1_shared_object.h#L46) |
| `FVM_Context` | struct | [src/core/runtime.hpp:345](../src/core/runtime.hpp#L345) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
