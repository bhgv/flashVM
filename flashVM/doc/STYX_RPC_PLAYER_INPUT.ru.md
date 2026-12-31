# Ввод FlashVM в паре с DisVM

[English](STYX_RPC_PLAYER_INPUT.md) · [Парный плеер](STYX_RPC_PLAYER.ru.md) · [Провайдер](../../disVM/native/media/INPUT.ru.md)

## Запуск

```sh
flashvm_styx_player --fd "$FD" --window --input devices/input devices/inputctl 2
```

FD — уже соединённый сеанс DisVM, не локальное устройство. Оба пути относительны к выданному пространству имён и различны, число касаний точно задаётся десятичным 0–16 (0 — без касаний). Опция также работает с `--connect`, `--listen`, `--daemon` в режиме DisVM, не в режиме FlashVM peer. Служба должна быть смонтирована и разрешена до запуска. Плеер сверяет точный текст ctl и читает необязательный байт завершения. Опрос каждые 10 мс до 1000 мс плюс заданные сроки RPC, затем одна попытка открытия данных. Первый EOF на запросе завершения разрешает простых провайдеров без наблюдения.

## Выбор маршрута ввода

По умолчанию ввод клавиатуры, мыши и касаний обрабатывает сам FlashVM.
Для обратной совместимости прежний явный `--input DATA CTL CONTACTS`
выбирает DisVM. Чтобы выдать доступ к DisVM, но начать с локального ввода:

```sh
flashvm_styx_player --fd "$FD" --window --input-route flashvm --input devices/input devices/inputctl 2
```

Начать через DisVM можно с `--input-route disvm` и теми же путями.
Для смены на работающем плеере контроллер DisVM записывает одну команду
в новый fid `/flash/.state` (со смещения ноль): `input disvm` или
`input flashvm`. Пример в Limbo:

```limbo
fd := sys->open("/flash/.state", Sys->OWRITE);
msg := array of byte "input disvm";
n := sys->write(fd, msg, len msg);
```

Снимок `.state` содержит `input.route` (действующий источник),
`input.requested` (запрошенный), `input.state` (local, waiting, ready,
unavailable, retiring, switching), `input.disvm` (0/1 — выданы ли пути).
Запись подтверждает приём запроса, не завершение смены. При смене оба
источника закрыты для гостя до завершения старого читателя и очистки состояния
на владельце VM; на паузе завершение ждёт возобновления. Неподтверждённое
отпускание клавиши/кнопки старого источника не должно вызвать событие.
Без выданных путей команда выбора DisVM отклоняется. При отказе DisVM нет
автоматического перехода на прямой ввод. Файлы, камера, микрофон и звук
не меняют маршрут. Сейчас переключается группа трёх видов ввода;
раздельные маршруты и фильтры остаются в роадмапе.

## В SWF

Например, назначьте обычные AS2-слушатели Key и Mouse, как и для автономного SWF:

```actionscript
var listener = {};
listener.onKeyDown = function() { trace(Key.getCode()); };
listener.onMouseDown = function() { trace("down: " + _root._xmouse); };
listener.onMouseWheel = function(delta) { trace(delta); };
Key.addListener(listener);
Mouse.addListener(listener);
```

У детерминированного тестового провайдера первая клавиша 65 (A), первое основное нажатие при x=102, прокрутка −1.5 строки. Снимок клавиш и позиция указателя опубликованы до callbacks. ClipActions, ввод в поле с фокусом и hit test проходят прежними маршрутами VM. Число касаний публикуется только при успешном допуске (до 16). В режиме touch-point адаптер использует TouchEvent, иначе преобразует primary в mouse down/move/up. Распознавание жестов, композиция/IME preedit и горизонтальная прокрутка не входят в DVI1. Подтверждённый текст и не-ASCII ввод передаются UTF-8 TEXT, а не выдуманными виртуальными кодами.

### Пример AS3 / AVM2

Для этого примера используйте SWF 11 (профиль Player 10.2) или новее.
В классе документа ставьте обычных типизированных слушателей; скрипту не
нужно знать маршрут устройства.

```actionscript
import flash.events.TouchEvent;
import flash.ui.Multitouch;

Multitouch.inputMode = "touchPoint";
stage.addEventListener("touchBegin", point);
stage.addEventListener("touchEnd", point);
stage.addEventListener("cancel", cancelled);

function point(event:TouchEvent):void {
    trace(event.touchPointID);
}

function cancelled(event:*):void {
    // Очистить собственные удержанные ID и отменить манипуляцию указателем.
}
```

[Полный тестовый класс](../tests/styxrpc/PairedInputMovie.as) использует
модификаторы клавиатуры, редактируемый TextField с фокусом, отменяемый
TextEvent, среднюю/основную кнопки мыши и два независимых ID касаний.
Собственный компилятор принимает TouchEvent, Multitouch и MultitouchInputMode
как импортируемые ссылочные классы; доступность API по-прежнему определяется
профилем фильма. Смена режима в процессе касания не меняет его маршрут.
Неизвестное давление даёт NaN. При RESET Stage получает прежнее событие
хоста FlashVM `cancel` один раз, если удерживались ЛКМ/СКМ или активное
сырое касание. На этом событии очищайте собственное состояние удержания.
Это отмена хостом на Stage, а не искусственные touchEnd/mouseUp/click.

## Владелец и жизненный цикл

Поток чтения проверяет полные записи и передаёт их в FIFO на 64 записи плюс одну запись производителя. При заполнении FIFO ожидает, не отбрасывая переходы. Владелец не выполняет RPC и доставляет до восьми записей на опрос, до двух опросов за итерацию; ожидание с читателем ограничено 10 мс. Каждый callback ограничен поколением сцены. Остановка, пауза или замена отменяет worker и отбрасывает старые недоставленные события. При отзыве/reset очищаются удержанные клавиши, очередь ввода, drag, нажатия ЛКМ/СКМ и отслеживаемые касания без искусственного mouseUp/click/touchEnd; при паузе — на первом возобновлённом такте владельца. Терминальная ошибка фиксируется до смены фильма. Когда выбран маршрут DisVM, нет запасной доставки локальных SDL клавиш, мыши, касаний и текста, даже при отказе или разрыве. Изменение размера и закрытие окна остаются операциями жизненного цикла хоста.

Прямой терминальный ввод теперь поддерживаемый маршрут по умолчанию; прежний механизм IDE hostInput не заменяет режим DisVM.

## Проверка

Используйте [исходный AVM1-тест парного режима](../tests/styxrpc/player-input-wire.cpp) и [пример DisVM с mount](../../disVM/native/media/tests/mounted_input.b). [Провайдер Linux evdev](../../disVM/native/media/EVDEV.ru.md) публикует клавиатуру и относительный указатель в mount DisVM: передайте разрешённые пути и число касаний 0. [Сквозной AVM1-тест](../tests/styxrpc/player-evdev-wire.cpp) использует pipe нативных записей, не физические устройства. Физическая приёмка, другие платформы, приёмка IME/жестов и остальных сценариев AVM2 и миграция старого терминала открыты.

[Встраиваемый провайдер SDL2](../../disVM/native/media/SDL_INPUT.ru.md) публикует ввод выбранного окна через те же файлы; пример через dummy SDL и отдельный сервер. Не подключён автоматически к старому терминалу/IDE.

В режиме эмуляции мыши контакт, не получивший основную кнопку при begin, не повышается позже; физическое отпускание не завершает нажатие, принадлежащее касанию, и наоборот. Сырой режим TOUCH_POINT независим.

[Терминальное окно как провайдер DisVM](STYX_RPC_TERMINAL_INPUT.ru.md) — явный режим `--terminal-input-fd` с двумя соединениями.

### Сквозной процессный тест AVM2

Headless-тест требует Linux, шрифты, StyxRPC, Python 3/fontTools, штатный
DisVM runtime и компилятор Limbo. Настройте runtime с
[нативным SDK лаунчера той же версии](../../disVM/runtime/TERMINAL-LAUNCH-CLI.md#build--сборка)
(`DVM_TERMINAL_LAUNCH_SDK`): минимальный runtime не монтирует парные сессии.
При раннем отказе супервизоры выводят оставшуюся диагностику соседних
процессов вместе с ошибкой ожидания. Из корня репозитория, для настроенного
каталога сборки FlashVM:

```sh
cd build/flashvm
cmake . -DFVM_DVM_INPUT_RUNTIME=/path/to/disvm \
  -DFVM_DVM_INPUT_LIMBO=/path/to/limbo
cmake --build . --target flashvm_paired_avm2_input_provider
cmake --build . --target flashvm_styx_player
ctest --output-on-failure -R flashvm_paired_avm2_input
```

Компилятор AS3 машины сборки собирается автоматически; готовый компилятор можно
указать через `FVM_NATIVE_AS3_COMPILER`. [Python-супервизор](../tests/styxrpc/paired_avm2_input.py)
генерирует оригинальный тестовый шрифт в VFS DisVM `/fonts/default.ttf`,
собирает SWF AVM2 и [контроллер Limbo](../tests/styxrpc/paired-avm2-input.b)
во временном каталоге, подключает [независимый терминал](../tests/styxrpc/paired-avm2-input-provider.c)
к DisVM и разрешает отправку событий только после готовности SWF.
Точный порядок trace проверяет вставку и запрет текста, дубликаты/сиротские
касания, единицы датчиков, смену режима во время касания, RESET и настоящий
щелчок после сброса. Контроллер читает фактические счётчики исполнения плеера
пока терминал ждёт; провайдер проверяет единственное открытие/закрытие захвата.
Это не проверка физического сенсора или SDL-окна. JIT-тест регистрируется
только при включённом JIT.

### Проверка переключения

[Супервизор](../tests/styxrpc/paired_input_route.py) собирает
[SWF 11](../tests/styxrpc/InputRouteMovie.as) и
[контроллер Limbo](../tests/styxrpc/paired-input-route.b), подключает
[отдельный провайдер](../tests/styxrpc/paired-input-route-provider.c) с двумя
несовмещающимися захватами и проверяет точный порядок trace. Проверяются
удержанные клавиши/кнопки, пауза, отозванные отпускания и запросы статуса.
В оконном варианте [SDL-проба](../tests/styxrpc/player-input-route-probe.c)
добавляет нативные клавиши, СКМ и касания (эмуляция мыши); ввод SDL в
режиме DisVM не приходит гостю, после возврата приходит новый, но не
старые отпускания. События проходят через SDL dummy, не через физические
устройства. Тестовые обёртки не входят в штатный плеер.

```sh
cmake --build . --target flashvm_paired_input_route_provider
cmake --build . --target flashvm_styx_player
ctest --output-on-failure -R paired_input_route
# При FVM_BUILD_DESKTOP_FRONTEND=ON:
cmake --build . --target flashvm_window_route_probe
ctest --output-on-failure -R window_input_route
```
