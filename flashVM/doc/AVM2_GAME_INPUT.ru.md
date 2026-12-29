# Опрос GameInput (FP11.8 / SWF21)

[English](AVM2_GAME_INPUT.md)

FlashVM v0.2783 подключает [переносимый нативный реестр контроллеров](GAME_INPUT_HOST.ru.md)
к ActionScript 3. GameInput, GameInputDevice и GameInputControl допускаются
начиная с FP11.8/SWF21 по вызывающему плану ABC и выбранному потолку API.
Общий каталог VM/компилятора отклоняет старые импорты; заимствование класса,
экземпляра или связанной функции не обходит допуск.

## Реализованное подмножество

| Класс | Статический / экземпляр | Публичные трейты |
| --- | --- | --- |
| GameInput | статический | isSupported, numDevices, getDeviceAt(index:int) |
| GameInput | экземпляр | constructor(), базовый EventDispatcher |
| GameInputDevice | экземпляр | id, name, numControls, enabled (чтение/запись), getControlAt(index:int) |
| GameInputControl | экземпляр | id, device, minValue, maxValue, value, базовый EventDispatcher |

Индекс с нуля. Вне диапазона — RangeError (номер эталонной реализации
2006); создание устройства/контрола через конструктор отклоняется.
Фиксированные трейты кроме enabled доступны только для чтения.
Неверное число аргументов даёт ArgumentError.
Начальный enabled=false; чтение value на выключенном или отключённом
устройстве даёт IOError. Отключённое устройство нельзя включить снова.
Метаданные и ссылки на описания/контролы остаются доступны пока гость
хранит старый объект. Контекст владеет одной идентичностью устройства
на живой маркер; устройство владеет постоянными идентичностями контролов.
В гостевых объектах нет заимствованных нативных указателей. GC удерживает
живые устройства; после отключения соответствующие корни удаляются.
Недостижимые циклы затем может освободить сборщик. Строки копируются
в управляемую кучу.

Хост выбирает частоту опроса и публикует полные снимки. Путь опроса читает
последний принятый снимок только у включённого устройства. Синтетические
события изменения пока не генерируются.

## Пример использования AS3

```actionscript
import flash.ui.GameInput;
import flash.ui.GameInputDevice;
import flash.ui.GameInputControl;

if (GameInput.isSupported && GameInput.numDevices > 0) {
    var pad:GameInputDevice = GameInput.getDeviceAt(0);
    pad.enabled = true;
    if (pad.numControls > 0) {
        var axis:GameInputControl = pad.getControlAt(0);
        trace(axis.id, axis.value);
    }
}
```

Для примера нужен хост, объявивший поддержку и подключивший устройство.
Фрагмент показывает реализованный договор; независимый исполняемый тест
собирает собственный ABC без внешнего SDK AS3.

## Тип события (0.2784)

GameInputEvent — final-подкласс Event, доступный по тому же профилю
FP11.8/SWF21. Конструктор принимает type:String, необязательные bubbles=false,
cancelable=false и device:GameInputDevice=null. Свойство device только для
чтения; неподходящие значения отклоняются с TypeError. Три константы
DEVICE_ADDED, DEVICE_REMOVED и DEVICE_UNUSABLE задают строки deviceAdded,
deviceRemoved и deviceUnusable соответственно. Старая вызывающая программа
не может разрешить или сконструировать этот класс и читать поле device
или новые константы через заимствованные объекты. Базовые методы Event
сохраняются. Поле хранит управляемую ссылку даже после отключения устройства;
clone сохраняет тип и ссылку, toString использует общую форматирующую
службу. Ручной dispatchEvent вызывает обычные AS3-обработчики через
EventDispatcher. Исторический точный текст toString ещё не сопоставлен.

[Справочник GameInputEvent](https://airsdk.dev/reference/actionscript/3.0/flash/events/GameInputEvent.html)
· [реализация](../src/avm2/payload_events.cpp) ·
[проверка события](../tests/avm2_game_input_event_test.inc).

## Пока не реализовано

Автоматические OS/SDL-адаптеры геймпадов, доставка DEVICE_ADDED,
DEVICE_REMOVED, DEVICE_UNUSABLE и CHANGE от хоста,
исторический порядок событий подключения/отключения, расписание
sampleInterval, кэширование выборок в ByteArray, динамические расширения
контролов и полное историческое сравнение errorID/драйверов. Пределы
нативного реестра — выбор ограниченной реализации, а не аппаратные
пределы Flash Player.

## Проверки

[ABC-тест](../tests/avm2_game_input.cpp) — 48 сочетаний SWF20/21/24,
AUTO/FP11.7/FP11.8/FP13, двух порядков корней и интерпретатора/нативного JIT.
Проверены допуск классов, рефлексия, заимствование, идентичность, ошибки
диапазона и типов, enabled, снимки, отключение/подключение и GC строк,
включая удержание живого устройства без локальных корней; 0.2784 добавляет
допуск, типизированный конструктор, clone, ручную доставку события
AS3-обработчику и удержание отключённого устройства через событие.
[C90](../tests/game_input.c) — изоляция и пределы хоста;
[каталог API](../tests/avm2_api_profiles.cpp) — 360 точных допусков GameInput;
[компилятор](../../disVM/compiler/test_as3_target.c) — отказ старых импортов
с ZWS и без него.

Источники: [выпуск FP11.8](https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793)
· [GameInput](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInput.html)
· [устройство](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInputDevice.html)
· [контрол](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInputControl.html).
