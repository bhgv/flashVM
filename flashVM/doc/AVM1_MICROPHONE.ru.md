# Публикация звука из Microphone в AVM1

[English](AVM1_MICROPHONE.md) · [Приём и публикация RTMP](AVM1_NET_STREAM.ru.md)

Класс Microphone даёт сценарию SWF 6–8 доступ к источнику, который явно
разрешил хост. Настольный плеер отправляет звук моно PCM через постоянный
RTMP или RTMPS. Тот же NetStream может публиковать видео камеры и данные AMF0.

## Настройка настольного плеера Linux

Соберите плеер SDL2 с `FVM_PLAYER_RTMP_SESSIONS=ON`. Команда
`flashvm_player --list-microphones` выводит имена входов SDL. Укажите
одно из них или `default`, чтобы разрешить текущий вход по умолчанию.
Например, запустите корневой SWF с диска и с UseNetwork в FileAttributes.

```sh
flashvm_player --async-loads --rtmp-sessions --microphone default movie.swf
```

Параметр `--mute` управляет выводом звука, поэтому доступен и при захвате.
Для публикации видео со звуком добавьте `--camera /dev/video0` и разрешите
совместимое устройство V4L2. Обычный допуск разрешает числовой loopback.
`--rtmp-endpoint` выбирает другое приложение по его точному адресу.
При замене корневого SWF новый контекст создаётся без прежнего допуска.
[Настройка адреса](AVM1_NET_STREAM.ru.md#приём-из-локального-приложения-rtmp)

```actionscript
var mic = Microphone.get();
var connection = new NetConnection();
var stream;

if (mic != null) {
    mic.setRate(22);
    mic.setGain(50);
    connection.onStatus = function(info) {
        if (info.code == "NetConnection.Connect.Success") {
            stream = new NetStream(connection);
            stream.attachAudio(mic);
            stream.attachVideo(Camera.get());
            stream.onStatus = function(state) {
                trace(state.code);
            };
            stream.publish("demo", "live");
        }
    };
    connection.connect("rtmp://127.0.0.1:19350/live");
}
```

Сценарий выбирает разрешённый источник и задаёт частоту PCM и усиление.
После открытия приложения он создаёт NetStream и присоединяет оба источника
перед публикацией. Плеер запускает захват SDL после подтверждения публикации
сервером. `attachAudio(null)` отсоединяет вход и сбрасывает ожидающие пакеты
звука. Видео может продолжаться в том же потоке. Для остановки потока вызовите
`close()`, а для закрытия приложения — `NetConnection.close()`.

## Управление и состояние

| Член класса | Действие |
| --- | --- |
| `Microphone.get([index])`, `Microphone.names` | Индекс ноль выбирает единственный разрешённый источник. Без допуска `get()` возвращает null, а `names` пуст. |
| `name`, `index`, `muted` | Имя хоста, нулевой индекс и состояние захвата. `Microphone.Unmuted` и `Microphone.Muted` поступают в `onStatus`. |
| `gain`, `setGain(value)` | Усиление от 0 до 100. При 50 сохраняется исходная амплитуда. Усиление применяется перед 16-битным насыщением. |
| `rate`, `setRate(kHz)` | Частоты PCM FLV 5,512, 11,025, 22,05 и 44,1 кГц представлены числами 5, 11, 22 и 44. Запрос 8 кГц выбирает 11,025 кГц. По умолчанию используется 11,025 кГц. |
| `activityLevel`, `silenceLevel`, `silenceTimeOut`, `setSilenceLevel(level[, milliseconds])` | Уровень — пик блока после усиления по шкале 0–100 или −1 до захвата. Порог активности по умолчанию 10, время ожидания тишины 2000 мс. Переходы вызывают `onActivity(active)`. Эти параметры управляют событиями, а PCM сохраняет свою временную шкалу. |

Передаются знаковые 16-битные отсчёты моно. Обработчик SDL копирует их
в кольцевую очередь длиной до 250 мс. Привязка к монотонным часам
оценивается по времени прихода блока и числу отсчётов. Владелец VM
отправляет ограниченные блоки с метками от начала публикации. Видео
помечается по тем же монотонным часам при передаче кадра владельцу.
Панель настроек микрофона Adobe Flash Player остаётся открытой задачей.

[Тест RTMP](../frontend/tests/rtmp_microphone.py) проверяет усиление, байты
PCM, метки, отсоединение и повторный захват. С тестовым драйвером Linux vivid
он проверяет пересечение звука и видео в одном потоке сообщений. Физическая
задержка входа и выхода зависит от выбранных устройств.

## Подавление эха

`mic.setUseEchoSuppression(true)` включает подавление для текущего
источника. Свойство `mic.useEchoSuppression` возвращает настройку.
По умолчанию она выключена. Плеер SDL сверяет захваченный звук с
последними 256 мс воспроизведения. При высокой корреляции амплитуда
блока плавно снижается до 12 дБ перед измерением активности,
публикацией и прослушиванием. Хост встраивания может прочитать [текущий запрос](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.ru.md) и подать уже проигранные отсчёты через [API опоры C89](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.ru.md). При передаче только PCM без опоры регулятор плавно возвращает обычное усиление. Это ограниченное корреляционное подавление, не полнодуплексный адаптивный AEC.
Тест AS3 проверяет ослабление, восстановление усиления и отключение
подавления на известных отсчётах.
[Подавитель](../src/standard/microphone_echo.cpp) ·
[Проверки захвата](../tests/reference/player9_capture_controls.inc)

Отдельный необязательный [FFT-режим разделения пяти полос](MICROPHONE_SPECTRAL.ru.md) переносит каждую пятую полосу в третью. Управляется хостом, по умолчанию OFF, не является адаптивным AEC.

## Локальное прослушивание в AS1/AS2 и AS3

После выдачи источника вызовите [`mic.setLoopBack()`](MICROPHONE_SET_LOOP_BACK.ru.md) или передайте true.
При наличии потокового звукового выхода запрос захвата действует и без
публикации. В AS3 `mic.soundTransform` копирует громкость и стереоматрицу.
Изменение применяется к уже звучащему голосу. Передача PCM через RTMP
сохраняет усиление входа без локальной матрицы. Вызов
`mic.setLoopBack(false)` останавливает прослушивание, сохраняя публикацию.
При смене частоты или остановке захвата текущий голос освобождается.
[Реализация](../src/standard/microphone_monitor.inc) ·
[Проверка отсчётов](../tests/reference/player9_monitor.inc)

## Подключить источник из хоста

Подключите [avm1_microphone.h](../include/flashvm/avm1_microphone.h) и
свяжите программу с FlashVM. После установки стандартной библиотеки
зарегистрируйте имя через [`fvm_avm1_set_microphone_source`](FVM_AVM1_SET_MICROPHONE_SOURCE.ru.md).
Владелец контекста вызывает [`fvm_avm1_microphone_rate`](FVM_AVM1_MICROPHONE_RATE.ru.md).
По запрошенной частоте запустите или перенастройте захват и передавайте
PCM через [`fvm_avm1_microphone_frame`](FVM_AVM1_MICROPHONE_FRAME.ru.md).
Хост владеет устройством, обработчиком и буфером PCM. Остановите захват
при нулевой частоте или закрытии контекста.
[Реализация захвата SDL](../src/multimedia/audio/sdl_microphone.c)

Ограничение выдачи по URL фильма — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:51](../include/flashvm/avm1_microphone.h#L51) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
<!-- source-links:end -->
