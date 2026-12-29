# Нативный интерфейс GameInput

[English](GAME_INPUT_HOST.md)

FlashVM v0.2782 вводит общий интерфейс хостовой поставки данных джойстиков,
геймпадов и иных контроллеров для R24. Адаптер платформы выбирает устройства
и разрешения, копирует описание каждого устройства и публикует полный
снимок значений. Реестр принадлежит контексту, не сцене или отдельному
SWF. Индекс устройства может меняться; маркер подключения не используется
повторно. После отключения старый маркер не управляет новым устройством.
По умолчанию поддержка выключена, даже при наличии физического устройства.

Это основа гостевого GameInput (допуск FP11.8/SWF21), а не реализация
ActionScript или конкретного OS-драйвера. Гостевой опрос и события
подключения описаны ниже; кэширование и аппаратные адаптеры ещё открыты.
Вызовы только из потока владельца, без GC-ссылок и callback.
Реестр выделяется лениво один раз; максимум 16 устройств × 64 контрола.
Идентификаторы 63 байта и имя 127 байт UTF-8 без NUL. Маркеры 1..2147483647;
исчерпание не допускает повторного использования. Это локальные пределы
реализации, не исторические ограничения Player. Снимки не нормализуются:
конечное значение должно попадать в заданный замкнутый интервал.

## API C89

| Функция | Назначение |
| --- | --- |
| [fvm_game_input_set_available](FVM_GAME_INPUT_SET_AVAILABLE.ru.md) | Объявить наличие хостового провайдера контроллеров у контекста. |
| [fvm_game_input_status](FVM_GAME_INPUT_STATUS.ru.md) | Прочитать доступность хоста и число подключённых устройств. |
| [fvm_game_input_attach](FVM_GAME_INPUT_ATTACH.ru.md) | Зарегистрировать одно подключение и скопировать описания и начальные значения. |
| [fvm_game_input_detach](FVM_GAME_INPUT_DETACH.ru.md) | Удалить одно живое подключение, уплотнив порядок перечисления. |
| [fvm_game_input_set_usable](FVM_GAME_INPUT_SET_USABLE.ru.md) | Отметить доступность подключённого маркера без отключения. |
| [fvm_game_input_get_usable](FVM_GAME_INPUT_GET_USABLE.ru.md) | Прочитать доступность независимо от поддержки провайдера. |
| [fvm_game_input_device_at](FVM_GAME_INPUT_DEVICE_AT.ru.md) | Копировать устройство по текущему индексу перечисления. |
| [fvm_game_input_device_info](FVM_GAME_INPUT_DEVICE_INFO.ru.md) | Копировать метаданные по стабильному маркеру подключения. |
| [fvm_game_input_control_at](FVM_GAME_INPUT_CONTROL_AT.ru.md) | Копировать описание контрола и его последнее принятое значение. |
| [fvm_game_input_publish](FVM_GAME_INPUT_PUBLISH.ru.md) | Опубликовать полный согласованный снимок без входа в гостевой код. |

## Порядок использования

1. Хост открывает разрешённый контроллер через свой OS API.
2. Объявляет поддержку, подключает устройство с идентификатором, описаниями и начальными значениями.
3. Если выборки недоступны без отключения, задаёт usable=0; при восстановлении usable=1.
4. При каждом доступном опросе публикует все контролы через [`fvm_game_input_publish`](../include/flashvm/game_input.h#L112).
5. Использует маркеры для чтения и отключения, не индексы.
6. Перед окончанием работы отключает провайдер. Удаление контекста освобождает копии автоматически.

[Тест C90](../tests/game_input.c) — воспроизводимый headless пример всех
операций с двумя контекстами, пределами, отказами без изменения состояния,
копированием строк, переподключением и сохранением поколения. Физические
устройства в этой серии не проверялись.

[Исторический GameInput API](https://airsdk.dev/reference/actionscript/3.0/flash/ui/GameInput.html)
· [выпуск FP11.8](https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793)
· [R24](SWF13_3D_ROADMAP.ru.md).

**0.2783:** [Опрос GameInput AVM2](AVM2_GAME_INPUT.ru.md) — FP11.8/SWF21, три класса, идентичность, enabled и выборки; события, кэш и OS-порты открыты.
**0.2784:** [Типизированный GameInputEvent](AVM2_GAME_INPUT.ru.md) — четвёртый класс FP11.8/SWF21, device, три константы, clone, ручная доставка AS3 и GC; автоматическая доставка хоста, CHANGE, кэш и OS-порты открыты.

**0.2785:** [Автоматические события GameInput](AVM2_GAME_INPUT.ru.md) — deviceAdded/deviceRemoved при опросе владельца, слабые источники, стабильная идентичность и схлопывание снимков; DEVICE_UNUSABLE, CHANGE, sampleInterval, кэш и OS-порты открыты.

**0.2786:** [CHANGE контролов GameInput](AVM2_GAME_INPUT.ru.md) — одно событие на изменённый включённый контрол за тик, включая возврат к прежнему значению; новые выборки отложены, выключение сбрасывает отметки; DEVICE_UNUSABLE, sampleInterval, кэш и OS-порты открыты.

**0.2787:** [События доступности GameInput](AVM2_GAME_INPUT.ru.md) — явная нативная доступность без отключения, типизированный DEVICE_UNUSABLE, стабильная идентичность и восстановление enabled; sampleInterval, кэш, полный исторический порядок событий и OS-порты открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_game_input_attach` | function | [include/flashvm/game_input.h:65](../include/flashvm/game_input.h#L65) |
| `fvm_game_input_control_at` | function | [include/flashvm/game_input.h:102](../include/flashvm/game_input.h#L102) |
| `fvm_game_input_detach` | function | [include/flashvm/game_input.h:71](../include/flashvm/game_input.h#L71) |
| `fvm_game_input_device_at` | function | [include/flashvm/game_input.h:92](../include/flashvm/game_input.h#L92) |
| `fvm_game_input_device_info` | function | [include/flashvm/game_input.h:97](../include/flashvm/game_input.h#L97) |
| `fvm_game_input_get_usable` | function | [include/flashvm/game_input.h:85](../include/flashvm/game_input.h#L85) |
| `fvm_game_input_publish` | function | [include/flashvm/game_input.h:112](../include/flashvm/game_input.h#L112) |
| `fvm_game_input_set_available` | function | [include/flashvm/game_input.h:50](../include/flashvm/game_input.h#L50) |
| `fvm_game_input_set_usable` | function | [include/flashvm/game_input.h:80](../include/flashvm/game_input.h#L80) |
| `fvm_game_input_status` | function | [include/flashvm/game_input.h:55](../include/flashvm/game_input.h#L55) |
<!-- source-links:end -->
