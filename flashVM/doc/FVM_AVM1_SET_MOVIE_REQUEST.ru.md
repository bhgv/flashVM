# fvm_avm1_set_movie_request

[English](FVM_AVM1_SET_MOVIE_REQUEST.md) · [Пример MovieClipLoader](AVM1_MOVIE_LOADER.ru.md) · [Доставка событий](FVM_AVM1_MOVIE_LOAD_EVENT.ru.md)

Назначает обработчик очереди хоста для методов ActionScript `loadClip()`
и `unloadClip()`. Подключите `flashvm/avm1_movie_loader.h` и библиотеку FlashVM.

```c
FVM_Result fvm_avm1_set_movie_request(FVM_Context *context,
                                     FVM_AVM1MovieRequest request,
                                     void *userdata);
```

`context` — живой контекст-владелец. Установите в нём стандартные объекты
до исполнения скрипта. `request` вызывается синхронно в потоке-владельце
контекста. Обработчик получает контекст, загрузчик, целевой клип, байты URL,
длину URL в байтах и `userdata`. Нулевой указатель загрузчика выбирает
навигацию по уровням без событий MovieClipLoader. Нулевой указатель URL с длиной ноль
означает выгрузку. Верните [`FVM_OK`](../include/flashvm/flashvm.h#L44) при приёме в очередь. Метод ActionScript
возвращает true при приёме и false при отказе. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46)
передаётся как ошибка VM.

При удержании запроса скопируйте URL и закрепите цель и переданный загрузчик через
`fvm_gc_pin()`. Выполняйте ввод-вывод за пределами обработчика. Доставляйте
события через `fvm_avm1_movie_load_event()` в безопасной точке в
потоке-владельце, когда передан загрузчик. Снимите закрепления после завершения или отмены.

Контекст заимствует `userdata` до следующей регистрации или уничтожения.
Два нулевых указателя отключают приём новых запросов. Отменой запросов
в своей очереди управляет хост. Результат [`FVM_OK`](../include/flashvm/flashvm.h#L44) означает успешную
регистрацию. Некорректное состояние контекста или ненулевой userdata
с нулевым обработчиком возвращают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47).

В настольном плеере показана регистрация очереди. Вызовите
`fvm_avm1_set_movie_request(context, 0, 0)`, чтобы отключить запросы,
сохранив контекст.
[Объявление](../include/flashvm/avm1_movie_loader.h) · [Подключение в плеере](../frontend/common/player_impl/navigation_bindings.inc) · [Принадлежность сцене](FVM_MOVIECLIP_STAGE_ATTACHED.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_movie_load_event` | function | [include/flashvm/avm1_movie_loader.h:56](../include/flashvm/avm1_movie_loader.h#L56) |
| `fvm_avm1_set_movie_request` | function | [include/flashvm/avm1_movie_loader.h:31](../include/flashvm/avm1_movie_loader.h#L31) |
| `FVM_AVM1MovieRequest` | callback typedef | [include/flashvm/avm1_movie_loader.h:26](../include/flashvm/avm1_movie_loader.h#L26) |
| `FVM_Context` | struct | [src/core/runtime.hpp:345](../src/core/runtime.hpp#L345) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../include/flashvm/gc.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
