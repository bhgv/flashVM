# fvm_movieclip_stage_attached

[English](FVM_MOVIECLIP_STAGE_ATTACHED.md) · [MovieClipLoader](AVM1_MOVIE_LOADER.ru.md) · [Обработчик очереди](FVM_AVM1_SET_MOVIE_REQUEST.ru.md)

С помощью `fvm_movieclip_stage_attached()` хост проверяет, осталась ли цель
асинхронной загрузки на сцене к моменту установки содержимого. Подключите
`flashvm/movieclip.h` и библиотеку FlashVM.

```c
FVM_Result fvm_movieclip_stage_attached(FVM_Context *context, FVM_Object *clip,
                                       FVM_Object *root, int *out);
```

Передайте живой контекст-владелец `context`, целевой клип `clip`, корень
нулевого уровня `root` и адрес переменной `int` как `out`. Оба объекта
заимствуются на время вызова. Выполняйте запрос в потоке-владельце вне
сборки мусора или уничтожения контекста.

При [`FVM_OK`](../include/flashvm/flashvm.h#L44) результат равен единице для клипа в нативном дереве корня
или любом из его зарезервированных уровней. Отсоединённая или отсутствующая
на сцене цель даёт ноль. Если в `root` передан другой клип, проверяется
только его нативное дерево. Некорректный клип, контекст или цепочка
предков дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). При выделении памяти под нативный
ключ возможен [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46). Операция не вызывает скриптов и
не меняет сцену.

Настольный плеер закрепляет цель и сохраняет запрос в очереди. В безопасной
точке перед заменой содержимого он вызывает
`fvm_movieclip_stage_attached(context, target, root, &attached)`.
Запрос для цели с `attached == 0` снимается с очереди.
[Объявление](../include/flashvm/movieclip.h) · [Обработка запроса](../frontend/common/player_impl/resource_service.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:344](../src/core/runtime.hpp#L344) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_stage_attached` | function | [include/flashvm/movieclip.h:287](../include/flashvm/movieclip.h#L287) |
| `FVM_Object` | struct | [src/core/runtime.hpp:209](../src/core/runtime.hpp#L209) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
