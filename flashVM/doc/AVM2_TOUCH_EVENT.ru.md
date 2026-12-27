# Player 10.1 TouchEvent и явные касания хоста (R09)

[English](AVM2_TOUCH_EVENT.md) · [Профили API](AVM2_API_PROFILE.ru.md) ·
[Урок AS3](../examples/actionscript/swf10_touch/README.ru.md) ·
[Урок хоста C90](../examples/embedding/touch_input/README.ru.md)

## Нативный класс

Первый класс, доступный только в профиле 10.1 нового фильтра имён —
flash.events.TouchEvent. До загрузки SWF 10 выберите [FVM_AVM2_API_FP10_1](../include/flashvm/avm2_api_profile.h#L19).
AUTO, FP10.0, FP9 и SWF 9 не разрешают этот класс ни статически в ABC,
ни через рефлексию. Конструктор принимает тип, признаки всплытия и
отмены, знаковый ID, признак основного контакта, локальные координаты,
размер, давление, связанный объект и модификаторы. Единая таблица
событий ввода обслуживает запись, clone, toString и типизированный
доступ. Обычная доставка Event обеспечивает всплытие и отмену.
Признак недоступности связанного объекта — только данные события,
а не новая проверка доступа.

Доступны восемь констант TOUCH_*. updateAfterEvent использует прежний
механизм запроса перерисовки Stage. Для событий скрипта используется
то же преобразование координат, что у MouseEvent; отсчёт хоста хранит
точные координаты сцены и результат обратного hit-test.

## Переносимый контракт хоста C90

Подключите [flashvm/touch.h](../include/flashvm/touch.h). Синхронный
вызов `fvm_input_dispatch_touch(context, phase, &sample)` использует
существующий защитный блок доставки, hit-test, удерживаемый путь
предков и бюджет работы. До доставки данные копируются; устройства
не открываются.

| Поле | Значение |
| --- | --- |
| struct_size | Установить sizeof([FVM_TouchSample](../include/flashvm/touch.h#L26)) |
| point_id | Знаковый ID контакта int AS3 |
| primary | 0 или 1, задаёт хост |
| stage_x, stage_y | Конечные пиксели сцены |
| size_x, size_y | Неотрицательный размер контакта или NaN |
| pressure | В [0,1] либо NaN |

```c
FVM_TouchSample contact;
contact.struct_size = (unsigned long)sizeof(contact);
contact.point_id = 11;
contact.primary = 1;
contact.stage_x = 30;
contact.stage_y = 40;
contact.size_x = 4;
contact.size_y = 6;
contact.pressure = 0.5;
status = fvm_input_dispatch_touch(context, FVM_TOUCH_EVENT_BEGIN, &contact);
```

Хост передаёт фазы [FVM_TOUCH_EVENT_BEGIN](../include/flashvm/touch.h#L14)/MOVE/END/TAP. В 0.2635
названия BEGIN/MOVE/END конфликтовали с прежним [FVM_TouchAction](../include/flashvm/gesture_recognizer.h#L17);
теперь имена отдельные, числовые значения не изменились. Каждый отсчёт независимо
проходит hit-test. Можно чередовать несколько ID без изменения основной
мыши, кнопки, перетаскивания и фокуса. Если нет Stage — [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49);
несовместимая активная VM — [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48); некорректные данные или
рекурсивный ввод — [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) до исполнения скрипта.
Ошибки обработчиков или бюджета возвращаются хосту.

## Отложенная доставка

Подключите [flashvm/input_queue.h](../include/flashvm/input_queue.h).
`fvm_input_enqueue_touch(context, phase, &sample)` копирует проверенный
отсчёт в общую FIFO жестов, мыши и клавиатуры. При захвате скрипт не
выполняется. При [`fvm_input_pump`](../include/flashvm/input_queue.h#L77) проверяются сцена и профиль, выбирается
цель, вызывается тот же синхронный диспетчер. Ошибка потребляет только
текущий элемент; новые элементы из callback не попадают в начальный пакет.
См. [контракт FIFO](INPUT_QUEUE.md).
Размер FIFO остаётся 1024 общих элемента; очередь привязана к потоку VM.

## Пока не реализовано

Это контракт доставки отдельных контактов. Он не ведёт таблицу
контактов устройства, не распознаёт tap или переходы наведения, не
создаёт мышиные события, не переключает автоматически доставку устройства
по [Multitouch.inputMode](AVM2_MULTITOUCH.ru.md), не доставляет жестовые события хоста
и не открывает физическое устройство. См. [классы жестов скрипта](AVM2_GESTURE_EVENTS.ru.md).
Поля AIR command/control доступны как данные; системное распознавание
модификаторов не заявлено. Точный исторический порядок строк,
преобразование 3D-координат для синтетических событий и межверсионная
доставка Stage требуют отдельной проверки.
Нативную привязку SDL/Android/других портов необходимо испытать
на реальных устройствах.

Справка: [Flash Platform API TouchEvent](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/events/TouchEvent.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_FP10_1` | enum constant | [include/flashvm/avm2_api_profile.h:19](../include/flashvm/avm2_api_profile.h#L19) |
| `fvm_input_dispatch_touch` | function | [include/flashvm/touch.h:48](../include/flashvm/touch.h#L48) |
| `fvm_input_enqueue_touch` | function | [include/flashvm/input_queue.h:56](../include/flashvm/input_queue.h#L56) |
| `fvm_input_pump` | function | [include/flashvm/input_queue.h:77](../include/flashvm/input_queue.h#L77) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_TOUCH_EVENT_BEGIN` | enum constant | [include/flashvm/touch.h:14](../include/flashvm/touch.h#L14) |
| `FVM_TouchAction` | enum | [include/flashvm/gesture_recognizer.h:17](../include/flashvm/gesture_recognizer.h#L17) |
| `FVM_TouchSample` | struct | [include/flashvm/touch.h:26](../include/flashvm/touch.h#L26) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
