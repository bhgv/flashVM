# fvm_advance

[English](FVM_ADVANCE.md) · [Объявление](../include/flashvm/flashvm.h#L97) · [Реализация](../src/swf/context_playback.cpp)

```c
#include <flashvm/flashvm.h>

FVM_Result fvm_advance(FVM_Context *context, double milliseconds);
```

Передайте контекст с фильмом, загруженным через [`fvm_load_memory`](../include/flashvm/flashvm.h#L90), и конечное
неотрицательное время с предыдущего вызова в миллисекундах. Функция
переводит время в такты по [текущей частоте Stage](FVM_STAGE_GET_FRAME_RATE.ru.md)
на входе. Частота, изменённая в обработчике кадра, применяется при следующем
вызове. Доля кадра переносится в него. Первый целый такт входит в кадр 1.
Звуковые уведомления, действия кадра и `onEnterFrame` следуют правилам
шкалы MovieClip.

Время передаёт хост в потоке владельца контекста. После продвижения рисуйте
тот же корень. Таймеры, ввод и отрисовка имеют свои вызовы хоста. [Корень](SWF_ROOT.ru.md) · [Шкала MovieClip](SWF_MOVIECLIP_TIMELINE.md) · [Таймеры](TIMERS.ru.md)

| Результат | Значение |
| --- | --- |
| [`FVM_OK`](../include/flashvm/flashvm.h#L44) | Все наступившие такты выполнены либо накоплена доля кадра. |
| [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) | Пустой контекст, неверное время, больше 65536 наступивших тактов или вызов во время продвижения, звукового уведомления, GC или завершения контекста. |
| [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) | В контексте отсутствует загруженный фильм либо корню нужна неподдерживаемая возможность SWF. |
| Другие ошибки | Отказ импорта корня или выполнения. Отказ импорта сохраняет накопленное время. После начала исполнения выполненные действия сохраняются. Оставшиеся такты неудачной порции отбрасываются. |

Успешный [`fvm_load_memory`](../include/flashvm/flashvm.h#L90) заменяет корень и сбрасывает часы. Неудачная загрузка
сохраняет оба. Во время текущей порции колбэк не может продвинуть часы ещё раз
или перезагрузить тот же контекст. Вызов работает в интерпретаторе и JIT. [Загрузка](SWF_LOADING.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `FVM_Context` | struct | [src/core/runtime.hpp:368](../src/core/runtime.hpp#L368) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
