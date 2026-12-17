# fvm_stage_get_frame_rate

[English](FVM_STAGE_GET_FRAME_RATE.md) · [Сцена и события](AVM2_SCENES_EVENTS.ru.md)

Текущая частота Stage задаёт срок следующего кадрового тика. Фильм AS3
может изменить частоту в обработчике кадра, ввода, таймера или render.

```c
#include <flashvm/stage.h>

FVM_Result fvm_stage_get_frame_rate(FVM_Context *context, double *out);
```

Передайте заимствованный контекст с основным SWF и адрес переменной
`double`. При успехе в `*out` записывается число кадров в секунду.
Начальная частота берётся из заголовка SWF. При нуле в заголовке
используется 12 кадров в секунду. Из AS3 можно задать `Stage.frameRate`
в диапазоне от 0,01 до 1000 кадров в секунду. Успешная замена фильма
устанавливает начальную частоту нового фильма.

Свяжите программу с FlashVM. Вызывайте функцию в потоке владельца.
Контекст и переменная результата живут до возврата функции. Функция
читает число без исполнения ActionScript и ожидания устройства.

| Результат | Значение |
| --- | --- |
| [`FVM_OK`](../include/flashvm/flashvm.h#L44) | Текущая частота записана. |
| [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) | В контексте отсутствует основной SWF. |
| [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) | Передан нулевой указатель либо контекст собирает или освобождает объекты или завершается. |

При ошибке переменная результата сохраняет прежнее значение. Для
планирования следующего кадра его период в миллисекундах равен
`1000.0 / rate`. После обработчиков прочитайте частоту снова.
Для передачи прошедшего времени используйте [fvm_advance](FVM_ADVANCE.ru.md).
Исходный заголовок доступен через [`fvm_swf_info`](../include/flashvm/swf.h#L53).

[Объявление](../include/flashvm/stage.h) ·
[Реализация](../src/swf/context_playback.cpp) ·
[Проверка часов](../tests/avm2_stage_render.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_Context` | struct | [src/core/runtime.hpp:369](../src/core/runtime.hpp#L369) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_get_frame_rate` | function | [include/flashvm/stage.h:51](../include/flashvm/stage.h#L51) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../include/flashvm/swf.h#L53) |
<!-- source-links:end -->
