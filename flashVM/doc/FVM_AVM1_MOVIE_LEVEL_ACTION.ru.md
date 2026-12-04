# fvm_avm1_movie_level_action

[English](FVM_AVM1_MOVIE_LEVEL_ACTION.md) · [Нумерованная загрузка](MOVIE_UNLOAD.ru.md) · [Принадлежность сцене](FVM_MOVIECLIP_STAGE_ATTACHED.ru.md)

Подключите `flashvm/avm1_movie_loader.h` и библиотеку FlashVM. Функция
разрешает строковое имя уровня AVM1 в нативную цель запроса хоста.

```c
FVM_Result fvm_avm1_movie_level_action(FVM_Context *context, const FVM_Value *selector,
                                      int create, FVM_AVM1MovieLevelAction action,
                                      void *userdata, int *matched);
```

Передайте живой контекст-владелец `context`, строку `selector`, например
`"_level7"`, и адрес целой переменной в `matched`. Допустимы десятичные
номера до [`FVM_AVM1_MOVIE_LEVEL_MAX`](../include/flashvm/avm1_movie_loader.h#L18). Для имени уровня `matched` получает
единицу. Для другой строки функция пишет туда ноль и возвращает
[`FVM_OK`](../include/flashvm/flashvm.h#L44), чтобы хост мог применить обычные правила клипов или навигации.
Ненулевой `create` разрешает резервирование отсутствующего положительного
уровня. Если отсутствующую цель нельзя зарезервировать, функция возвращает
[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49).

Поток-владелец синхронно вызывает `action` и передаёт контекст,
заимствованную цель, номер уровня и исходный `userdata`. Обработчик
закрепляет цель, если сохраняет её после возврата. Используйте
обработчик для постановки работы в очередь. Выполняйте ввод-вывод и
замену содержимого после возврата в безопасную точку потока-владельца.
При отказе обработчика новый резерв освобождается и его результат
возвращается вызывающему. Неверные аргументы или состояние дают
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). При невозможности выделить корень функция
может вернуть [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46).

Настольный плеер передаёт цель GetURL2 и копирует URL и закрепляет
цель в обработчике. Для пустого URL фильма плеер передаёт `create`,
равный нулю, и выбирает выгрузку в обработчике.
[Объявление](../include/flashvm/avm1_movie_loader.h) · [Запрос в плеере](../frontend/common/player_impl/navigation_requests.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_movie_level_action` | function | [include/flashvm/avm1_movie_loader.h:44](../include/flashvm/avm1_movie_loader.h#L44) |
| `FVM_AVM1_MOVIE_LEVEL_MAX` | macro / define | [include/flashvm/avm1_movie_loader.h:18](../include/flashvm/avm1_movie_loader.h#L18) |
| `FVM_AVM1MovieLevelAction` | callback typedef | [include/flashvm/avm1_movie_loader.h:36](../include/flashvm/avm1_movie_loader.h#L36) |
| `FVM_Context` | struct | [src/core/runtime.hpp:343](../src/core/runtime.hpp#L343) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
