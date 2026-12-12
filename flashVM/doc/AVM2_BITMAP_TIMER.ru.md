# Растровые изображения, геометрия и таймеры SWF 9

[English](AVM2_BITMAP_TIMER.md) · [План завершения SWF 9](SWF9_COMPLETION.ru.md)

Растровые объекты AS3 используют общее с AVM1 хранилище пикселей и
сохранённые заливки. Из скрипта можно показать изменяемый растр, залить им
фигуру или нарисовать в другой растр. Геометрические запросы читают текущее
дерево в логических пикселях Stage. Таймеры используют очередь плеера и
вызывают обработчики в потоке владельца VM.

## BitmapData и Bitmap

| API | Поведение в этой версии |
| --- | --- |
| `BitmapData(width, height, transparent = true, fillColor = 0xffffffff)` | Создаёт растр в текущей VM. Каждая сторона составляет от 1 до 2880 пикселей. Цвета задаются в ARGB. Свойства `width`, `height`, `transparent` и `rect` доступны для чтения. Ошибка ArgumentError #2015 соответствует недопустимому размеру или обращению после освобождения. |
| `getPixel`, `getPixel32`, `setPixel`, `setPixel32` | Читают и пишут RGB или ARGB по целочисленным координатам. 24-битная запись сохраняет альфу. Чтение вне растра возвращает ноль. |
| `getPixels(rect)`, `setPixels(rect, bytes)` | Передают слова ARGB по строкам между обрезанной областью и ByteArray. |
| `clone`, `dispose` | Клонирование копирует пиксели в собственный буфер. Освобождение удаляет пиксели и закрывает доступ к этому растру. |
| `fillRect`, `copyPixels`, `copyChannel`, `scroll`, `floodFill` | Меняют растр-приёмник. Нативный код ограничивает область границами исходного и целевого растра. У `copyPixels` есть необязательные альфа-растр, его начало и флаг смешивания. |
| `getColorBoundsRect`, `threshold`, `merge`, `noise` | Возвращают границы цвета под маской, записывают пиксели по беззнаковому сравнению, смешивают отдельные каналы или заполняют растр шумом по зерну. |
| `draw(source, matrix, colorTransform, blendMode, clipRect, smoothing)` | Рисует растр или узел сцены в целевой BitmapData. Последние пять аргументов необязательны. Матрица AS3 приводится к формату общего растеризатора. |
| `Bitmap(bitmapData = null, pixelSnapping = "auto", smoothing = false)` | Узел сцены с изменяемыми свойствами `bitmapData`, `smoothing` и `pixelSnapping`. Для привязки к пикселям доступны `PixelSnapping.AUTO`, `ALWAYS` и `NEVER`. Значение null очищает рисунок. |
| `Graphics.beginBitmapFill(bitmap, matrix = null, repeat = true, smooth = false)` | Текущая заливка удерживает пиксели источника. Матрица переводит координаты изображения в координаты фигуры. Флаги `repeat` и `smooth` задают повтор и сглаживание. |

`BitmapData` и узлы сцены подходят для передачи через `IBitmapDrawable`.
`Bitmap` и фигура с растровой заливкой могут использовать один источник.
Запись пикселей запрашивает обновление экрана. При смене источника у `Bitmap`
меняется сохранённый контур изображения этого узла, остальные узлы продолжают
использовать прежний источник.

В плане остаются типизированный ColorTransform, блокировка
обновления, дополнительные методы BitmapData,
классы растров из `SymbolClass`, Loader для изображений, текст и медиа AS3.
[Привязка значений](../src/avm2/bitmap_values.cpp) ·
[Привязка Bitmap](../src/avm2/bitmap_display.cpp) ·
[Graphics](../src/avm2/graphics.cpp) ·
[Хранилище пикселей](../src/standard/bitmap_state.hpp)

### Передача пикселей через ByteArray

`getPixels(rect)` копирует пересечение прямоугольника с растром в новый
ByteArray с порядком big-endian. Позиция равна длине буфера. Перед чтением
или копированием установите позицию в ноль. Область без пикселей даёт
пустой буфер.

`setPixels(rect, bytes)` читает беззнаковые слова ARGB в текущем порядке
байтов буфера и продвигает курсор на четыре байта за пиксель. Непрозрачный
растр сохраняет непрозрачность. Если буфер закончился раньше, метод
сохраняет записанные пиксели и вызывает EOFError #2030. Неполное слово
остаётся непрочитанным. Растеризатор и `getPixel32` используют одни и те
же прямые значения RGBA. При пакетной записи RGB округляется по правилам Flash Player для
неполной альфы. Остальные способы записи пока используют прежние правила.
[Нативная передача](../src/avm2/bitmap_bytes.cpp) · [Исходник теста](../tests/fixtures/avm2/demo/BitmapsMovie.as)

## Фильтры

`BlurFilter(blurX = 4, blurY = 4, quality = 1)` хранит радиусы в пикселях
и число проходов. `ColorMatrixFilter(matrix = null)` использует 20
коэффициентов RGBA. `null` при создании даёт единичную матрицу.

Остальные конструкторы Player 9 включают `DropShadowFilter`, `GlowFilter`,
`BevelFilter`, `GradientGlowFilter`, `GradientBevelFilter`,
`ConvolutionFilter` и `DisplacementMapFilter`. Свойства из конструктора
доступны для чтения и записи. `clone()` копирует параметры фильтра.
Карта смещений удерживает исходный `BitmapData`. `BitmapFilterQuality`,
`BitmapFilterType` и `DisplacementMapFilterMode` предоставляют константы.

Присваивание `DisplayObject.filters` копирует список и параметры в
нативные данные сцены. Чтение возвращает отдельный `Array` с копиями
фильтров. С активным фильтром `cacheAsBitmap` возвращает `true`.
Присваивание `[]` или `null` снимает фильтры и восстанавливает явное
значение кэширования. `BitmapData.applyFilter(source, sourceRect, destPoint, filter)`
обрабатывает указанный прямоугольник в целевой карте пикселей.
`generateFilterRect(sourceRect, filter)` возвращает область результата.
[Привязки](../src/avm2/filters.cpp) · [Сцена](../src/standard/clip_filters.cpp) · [Проверка пикселей](../tests/avm2_bitmaps.cpp)

## Геометрия

`localToGlobal(point)` и `globalToLocal(point)` возвращают новый `Point`.
Они используют нативную мировую матрицу и обратную ей матрицу. Для необратимой
матрицы координаты результата равны NaN. `getBounds(target)` включает обводки,
`getRect(target)` исключает их. Оба возвращают новый `Rectangle` в координатах
объекта target. `hitTestPoint(x, y, shapeFlag = false)` принимает координаты
Stage и проверяет габариты, а с флагом true проверяет закрашенную фигуру с
масками. `hitTestObject(other)` сравнивает габариты двух объектов в мировых
координатах.

`Point` поддерживает `x`, `y`, `length`, `clone`, `add`, `subtract`,
`equals`, `normalize` и `offset`. У `Rectangle` доступны размеры, края и углы,
`clone`, проверки вложенности, пересечение, объединение, `inflate`, `offset`
и операции с пустым прямоугольником. Список имён хранится в привязке.
[Геометрические запросы](../src/avm2/display_geometry.cpp) ·
[Привязка Point и Rectangle](../src/avm2/bitmap_values.cpp)

## Timer и отложенные вызовы

- `new Timer(delay, repeatCount = 0)` принимает время в миллисекундах.
  Задержка конечна и неотрицательна, число повторов целое и неотрицательное.
  Нулевой счётчик повторов задаёт непрерывную работу. Свойства `delay` и
  `repeatCount` изменяемы. `running` и `currentCount` доступны для чтения.
- `start()` запускает отсчёт. `stop()` отменяет регистрацию и сохраняет
  счётчик, `reset()` ещё и обнуляет его. Смена задержки у запущенного таймера
  начинает новый интервал. Минимальный интервал очереди составляет 1 мс.
- `TimerEvent.TIMER` поступает после увеличения счётчика.
  `TimerEvent.TIMER_COMPLETE` поступает после последнего тика конечной серии,
  если обработчик оставил её активной. Оба события используют EventDispatcher.
  `updateAfterEvent()` запрашивает обновление экрана.
- `setTimeout(callback, delay, ...args)` и `setInterval(callback, delay, ...args)`
  удерживают функцию и её аргументы. Они возвращают локальный для контекста
  номер `uint`. Его принимают `clearTimeout(id)` и `clearInterval(id)`.
  Очередь вмещает до 1024 вызовов с 256 аргументами на вызов.
  `getTimer()` возвращает время контекста в знаковых 32-битных миллисекундах.

Плеер опрашивает очередь в потоке владельца. Встраивающее приложение
использует [`fvm_timers_next_delay`](../include/flashvm/timers.h#L34) для расчёта времени ожидания и
[`fvm_timers_poll`](../include/flashvm/timers.h#L22) для доставки. На одну регистрацию доставляется максимум
один тик за опрос. Перед доставкой проверяется текущая запись, поэтому
предыдущий обработчик может отменить или перенести следующий вызов
в рамках одного опроса.
[Привязка Timer](../src/avm2/timer.cpp) ·
[Функции таймеров](../src/avm2/timer_utility.cpp) ·
[Опрос очереди](../src/standard/timer_poll.cpp)

[Сборка и запуск тестовых фильмов](../tests/fixtures/avm2/README.ru.md#растры-и-таймеры)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_timers_next_delay` | function | [include/flashvm/timers.h:34](../include/flashvm/timers.h#L34) |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
<!-- source-links:end -->
