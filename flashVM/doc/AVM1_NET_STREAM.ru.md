# Воспроизведение локального или HTTP FLV в AVM1

[English](AVM1_NET_STREAM.md) · [Встроенный Video](AVM1_VIDEO.ru.md) · [Совместимость SWF 1–8](SWF8_ROADMAP.ru.md)

Разместите на шкале времени пустой экземпляр Video с именем `screen`.
Положите рядом с SWF файл `demo.flv` с кадрами ScreenVideo v1. В скрипте
кадра SWF 7 или 8 откройте локальное соединение и свяжите поток с экраном.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
screen.attachVideo(stream);
stream.onStatus = function(info) {
    trace(info.code);
};
stream.play("demo.flv");
```

Запустите `flashvm_player --loads 2 movie.swf`. Две загрузки нужны для
SWF и файла FLV. Настольный плеер разрешает адрес по обычным правилам
загрузки.
В сборках с соответствующим провайдером принимаются адреса HTTP и HTTPS.
С `--async-loads` плеер может вывести первый декодированный кадр, пока
HTTP-ответ ещё загружается. Шкала ждёт, пока буфер короче заданного запаса,
или когда достигнут последний буферизованный момент и ожидаются новые
данные. Изображение занимает авторский прямоугольник Video. Свойства
`screen.width` и `screen.height` возвращают размеры декодированного кадра
в пикселях. Свойство `screen.smoothing` управляет выборкой.

| Операция | Поведение |
| --- | --- |
| `connection.connect(null)` | Открывает локальное соединение, возвращает `true` и может передать `NetConnection.Connect.Success` в `onStatus`. Для воспроизведения файла используйте аргумент null. |
| `connection.connected` и `connection.uri` | Состояние соединения и null для локального URI. Оба свойства доступны для чтения. |
| `connection.close()` | Останавливает воспроизведение и сбрасывает ожидающие загрузки связанных потоков. Для открытого соединения передаёт `NetConnection.Connect.Closed`. |
| `new NetStream(connection)` | Создаёт состояние воспроизведения для указанного локального соединения. Поток удерживает соединение. |
| `screen.attachVideo(stream)` | Выводит поток на размещённом Video. Аргумент `null` отключает источник и очищает поверхность. Объекты удерживают связи до отсоединения или общей сборки мусора. |
| `stream.play(url)` | Заменяет прежний запрос и ставит GET в очередь. После приёма первого пакета звука или видео приходит `NetStream.Play.Start`. Если загрузка отклонена или файл отсутствует, приходит `NetStream.Play.StreamNotFound`. Ошибка формата или кадра возвращает `NetStream.Play.Failed`. |
| `stream.pause(flag)` | `true` ставит на паузу, `false` возобновляет. Вызов без аргумента переключает состояние. |
| `stream.seek(seconds)` | Ставит перемотку к предыдущему ключевому кадру в очередь, в том числе на паузе. Профиль SWF 8 передаёт `NetStream.Seek.Notify` до смены кадра и позиции. В профиле SWF 7 успешная перемотка проходит без уведомления. Для позиции вне диапазона передаётся `NetStream.Seek.InvalidTime` с последней доступной позицией в поле `details`, в секундах. |
| `stream.close()` | Освобождает декодер и данные, отменяет приём запоздалого ответа. Текущий кадр можно убрать методом `Video.clear()`. |
| `stream.time` | Подтверждённое время воспроизведения в секундах, обновляемое при опросе владельца. |
| `stream.bytesLoaded` и `stream.bytesTotal` | Число принятых байтов и итоговый размер источника. |
| `stream.bufferLength` | Длительность сохранённых данных после текущей позиции в секундах. Во время `NetStream.Seek.Notify` длина буфера равна нулю. |
| `stream.setBufferTime(seconds)` | Задаёт запас буфера перед началом или продолжением движения шкалы. По умолчанию 0,1 секунды. По завершении ответа доступные данные могут выводиться сразу. |
| `stream.bufferTime` | Требуемый запас буфера в секундах. Доступно для чтения. |
| `stream.onMetaData = function(info) { … }` | Получает первый распознанный объект или массив ECMA из AMF0, когда данных уже достаточно для движения шкалы. Ранняя перемотка может пропустить этот вызов. Перемотка в начало в профиле SWF 8 снова доставляет исходные метаданные, когда они доступны. |

Первый пригодный пакет вызывает `NetStream.Play.Start`. При начальном
заполнении первый кадр может появиться до движения шкалы. Если метаданные
записаны в начале FLV, они поступают перед первым `NetStream.Buffer.Full`.
Состояние буфера сообщается примерно раз в секунду. При задержке HTTP
события `NetStream.Buffer.Empty` и `NetStream.Buffer.Full` могут прийти в
одном отчёте. После перемотки на паузе возобновление потока с ранее
заполненным буфером сообщает о его повторном заполнении. Следующий
отчёт может содержать оба перехода.

После проигрывания всех данных приходит `NetStream.Play.Stop`, последний
кадр остаётся видимым. Итоговый отчёт о буфере приходит после `Play.Stop`.
Профиль SWF 7 передаёт `NetStream.Buffer.Empty`. Профиль SWF 8 может также
посылать `NetStream.Buffer.Flush` при опустошении буфера после завершения
загрузки и в итоговом отчёте. Клип короче заданного запаса может завершиться
без `Buffer.Full`. Его итоговое событие — `Buffer.Empty` в профиле SWF 7
и `Buffer.Flush` в профиле SWF 8. В объекте события есть поля `code` и
`level`. Запуск другого источника или перемотки в обработчике отменяет
оставшиеся события прежнего отчёта.

Приложение настраивает приёмник через [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L81),
закрепляет получателя запроса и передаёт сырое тело FLV через
[`fvm_avm1_data_update`](../include/flashvm/avm1_data.h#L137) с фазой [`FVM_AVM1_DATA_COMPLETE`](../include/flashvm/avm1_data.h#L14) и исходным
serial на том же потоке. Тело заимствовано на время вызова. VM владеет
своей копией. Если указан флаг [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L22), приложение
может передавать очередные непустые части через [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17).
В завершении всё равно передаётся полное тело, включая эти части.
По-прежнему можно передавать только счётчик прогресса. В простое вызывайте [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L51) из потока
владельца. Настольный цикл уже это делает. Достижимая связь с Video
удерживает поток. Перенос графа с работающим потоком и его локальным
соединением остаётся открытым.

В FLV версии 1 ядро использует встроенный декодер ScreenVideo v1 на zlib и
поддерживает моно- и стереодорожки PCM (нативный порядок байтов и little-endian),
SWF ADPCM, MP3 и вариант MP3 с частотой 8 кГц. Тег ADPCM не хранит число
отсчётов. Декодер учитывает все полные коды отсчётов в пределах тега.
В сборке MEDIA также доступны Sorenson Spark, VP6, VP6 с альфа-каналом,
ScreenVideo v2, AAC, H.264 (AVC) и монофонический Nellymoser при наличии декодеров в SDK.
См. [временную семантику и пределы AVC](FLV_AVC_PLAYBACK.ru.md).
Специальные коды Nellymoser задают частоту 8 или 16 кГц без учёта поля
SoundRate. Общий код использует частоту из дескриптора. В одном теге
Nellymoser не более 32 полных блоков по 64 байта.
Видеодорожка начинается ключевым кадром. Звуковая дорожка FLV может
проигрываться без связи с Video. При воспроизводимом видео неподдерживаемые
звуковые теги пропускаются. Для звука нужен PCM-выход хоста. Пауза и перемотка
останавливают нативный голос и планируют вывод с новой позиции. Устройство
может завершить вывод уже смешанных сэмплов.

При загрузке FLV с двумя декодируемыми дорожками позиция и новые порции
звука останавливаются на конце более короткого буфера. Пока позиция
удерживается, звук до конца общего буфера может доиграть. После EOF
доигрывает и более длинная дорожка. При задержке свыше 50 мс выдача звука
возобновляется с учётом общих часов. `NetStream.Play.Stop` ждёт завершения
последнего нативного голоса. Устройство может ещё выводить PCM из своей
очереди.
[Тесты двух дорожек](../tests/avm1_flv_audio.cpp) ·
[Тест настольного вывода SDL](../frontend/tests/progressive_flv.py) ·
[Тест меток звука и видео](../frontend/tests/netstream_av_sync.py)

Каждый поток хранит до 16 МиБ входных байтов и до 16 МиБ декодированного
звука в пределах установленного бюджета. Поток поддерживает до 65 535
видеопакетов, восемь декодируемых кадров на опрос и шестнадцать связанных
Video. При воспроизведении двух дорожек настольный микшер добавляет PCM
в тот же голос, когда запас опускается ниже 100 мс. Он заполняет очередь
до 200 мс в пределах общего буфера во время загрузки. Пополнение сохраняет
фазу преобразования частоты и освобождает уже прочитанные отсчёты.
При воспроизведении только звука или использовании прежнего обработчика
порция PCM содержит до 100 мс во время загрузки или воспроизведения видео
и до 250 мс после EOF файла со звуком. Публикация, привязка звука к MovieClip
и камера относятся к отдельным интерфейсам.

## Сравнение с Macromedia Flash Player

Для эталонных запусков используются Windows-плееры 7.0.19.0 и 8.0.22.0
под Wine. Тест выдаёт сгенерированные SWF и FLV с кадрами ScreenVideo
по HTTP на loopback и принимает трассу обратных вызовов от SWF. Восемь
сценариев охватывают полный ответ, клип короче заданного запаса буфера,
перемотку при воспроизведении, перемотки на паузе до и после начального
заполнения, перемотки в начало на обеих стадиях и две задержки HTTP.
FlashVM выбирает профиль уведомлений по
версии SWF, вызвавшего `play()`. При отдельном прогоне SWF 7 на плеере
8.0.22.0 тот также посылал `Buffer.Flush`.

При запущенном дисплее Wine и доступном плеере 8.0.22.0 выполните команду
из корня репозитория для воспроизведения трассы с задержками HTTP.

```sh
python3 flashVM/frontend/tests/netstream_reference.py 8 stall --check --command wine /path/to/SAFlashPlayer.exe
```

Проверка сверяет порядок вызовов, уровни событий, метаданные и положение
шкалы на паузе. Повторы `Buffer.Flush` и итоговый отчёт о завершении
загрузки зависят от момента опроса и оставшихся кадров. Трасса включает
числовые замеры. CTest запускает эти сценарии в интерпретаторе и JIT
настольного FlashVM.

Тест синхронизации задаёт четыре смены цвета ScreenVideo и импульса PCM
с шагом 400 мс. Он записывает видимые цвета через `BitmapData.draw` и
проверяет позиции звуковых отсчётов SDL или PCM оригинального плеера.
Для запуска оригинального плеера подготовьте дисплей Wine и запись
стерео PCM 48 кГц со знаковыми 16-битными отсчётами little-endian с
выхода, который работает в темпе воспроизведения. Передайте путь к этому
файлу перед командой плеера.

```sh
python3 flashVM/frontend/tests/netstream_av_sync.py --capture /path/to/capture.s16 \
  --reference wine /path/to/SAFlashPlayer.exe
```

При запуске 8.0.22.0 под Wine с записью ALSA в темпе воспроизведения
сохранились все три интервала PCM по 400 мс. Относительное смещение между
сменами цвета и метками PCM отклонялось от значения первой метки до 32 мс.
Тест измеряет изменения синхронизации. Задержку вывода на физических
устройствах ещё предстоит измерить.
[Запись и сверка трассы](../frontend/tests/netstream_reference.py) ·
[Тест синхронизации](../frontend/tests/netstream_av_sync.py) ·
[Справочник ActionScript 2.0](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html) ·
[Архив Windows-плееров](https://archive.org/details/standaloneflashplayers)

[Привязка классов](../src/standard/connection/net_stream_class.cpp) ·
[Воспроизведение](../src/standard/connection/net_stream_playback.cpp) ·
[Индекс пакетов FLV](../src/standard/connection/flv_playback.cpp) ·
[Проверка воспроизведения](../tests/avm1_net_stream.cpp) · [Проверка звука](../tests/avm1_flv_audio.cpp) · [Декодирование FLV ADPCM](../src/standard/connection/flv_audio_pcm.cpp) · [Декодирование Nellymoser](../src/standard/connection/flv_audio_nellymoser.cpp)

## Чтение пикселей порционного видео в AS3

`NetStream.checkPolicyFile` по умолчанию равно false. Установите true
перед `play()`, если SWF нужно скопировать пиксели FLV с другого
домена в `BitmapData`. Запрос сохраняет значение на момент `play()`.
Встроенный HTTP-транспорт применяет свою политику загрузки данных
при перенаправлениях. Он выдаёт допуск к пикселям, когда применимая
основная политика получена у конечного сервера, а данные пришли от того
же разрешённого сетевого узла.

Растеризатор проверяет поверхность при чтении, в том числе внутри
поддерева объектов сцены. Для своего домена требуется итоговый URL.
Для другого домена требуется допуск домену запросившего SWF. При
отказе AS3 выдаёт `SecurityError #2123` и сохраняет пиксели назначения.
Настольный плеер сообщает итоговый URL по завершении передачи, поэтому
показ может начаться раньше допуска к чтению. Закрытие или замена потока
отменяет допуск к оставшемуся кадру. Внешний поставщик передаёт итоговый
URL через [`fvm_avm1_data_update`](FVM_AVM1_DATA_UPDATE.ru.md).

RTMP не использует этот флаг. Серверный допуск к выборке пикселей RTMP
остаётся открытым.
[Политика владельца](../src/standard/connection/net_video_access.cpp) ·
[Тест AS3](../tests/fixtures/avm2/demo/Player9VideoPolicyMovie.as)

## Приём из локального приложения RTMP

В Linux включите `FVM_PLAYER_RTMP_SESSIONS=ON` и загрузчик HTTP
(`FVM_PLAYER_HTTP=ON` или `FVM_PLAYER_SOCKET_HTTP=ON`). CMake собирает
[встроенную librtmp](../../external/README.md). Запустите исходный локальный SWF 8
с UseNetwork в FileAttributes.

```sh
flashvm_player --async-loads --rtmp-sessions movie.swf
```

`NetConnection.connect()` открывает сессию приложения. Запускайте поток
после `NetConnection.Connect.Success`. Когда сервер завершает передачу,
поток доигрывает буфер и освобождает свой идентификатор. Вызов
`NetStream.close()` также освобождает поток. Следующий `play()` использует
то же соединение. В одном соединении одновременно работает один поток
приёма. `NetConnection.close()` закрывает всю сессию. При отключении
сервера событие сообщает об ошибке или закрытии в зависимости от стадии
соединения.

```actionscript
var connection = new NetConnection();
var stream;
connection.onStatus = function(info) {
    if (info.code == "NetConnection.Connect.Success") {
        stream = new NetStream(connection);
        screen.attachVideo(stream);
        stream.play("demo");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

`screen` — экземпляр Video на шкале, на котором отображается FLV. Для
повторного запуска можно вызвать `play()` из `NetStream.Play.Stop`.
Параметр `--rtmp-endpoint rtmp://host:port/app` разрешает одно точное
приложение вместо числового loopback. RTMP принимает звук, видео
и пакеты данных FLV. [Тест loopback](../frontend/tests/rtmp_sessions.py)
проигрывает два потока и проверяет, что сервер принял одно TCP-соединение.
[Настройка транспорта](FVM_AVM1_SET_RTMP_TRANSPORT.ru.md) ·
[Доставка событий](FVM_AVM1_RTMP_UPDATE.ru.md)

### Точный адрес IPv6 или RTMPS

В разрешении приложения можно указать литерал IPv6 в квадратных скобках
или имя DNS. Передайте тот же адрес в `connect()` внутри SWF. Для `rtmps://`
включите `FVM_PLAYER_RTMP_SESSIONS=ON` и `FVM_PLAYER_RTMP_TLS=ON` с
OpenSSL 1.1.1 или новее. Плеер проверяет цепочку сертификата и имя DNS или
IP-адрес до передачи команд RTMP по TLS 1.2 или новее. По умолчанию
используется системное хранилище доверия. Параметр `--http-ca-file`
выбирает явный набор доверенных сертификатов PEM.

```sh
flashvm_player --async-loads --rtmp-sessions --rtmp-endpoint 'rtmp://[::1]:19350/live' movie.swf
flashvm_player --async-loads --rtmp-sessions --rtmp-endpoint rtmps://media.example:19351/live movie.swf
```

`NetConnection.call()` отправляет AMF0 через то же соединение. Запросы
`FCSubscribe` и `FCUnsubscribe` принимают имя потока. Поддерживающий их
сервер может вызвать `onFCSubscribe` или `onFCUnsubscribe` на соединении.
[Вызовы RTMP](AVM1_NET_REMOTING.ru.md#вызовы-через-постоянный-rtmp) ·
[Тест адреса и команд](../frontend/tests/rtmp_commands.py)

### Публикация кадров камеры и данных AMF0

Команда `flashvm_player --async-loads --rtmp-sessions --camera /dev/video0 movie.swf`
разрешает локальному SWF одно устройство Linux V4L2 и приложение RTMP.
После `NetConnection.Connect.Success` создайте NetStream с источником
`Camera.get()`. `NetStream.publish("camera", "live")` открывает публикацию
в том же соединении. Режимы `record` и `append` передают серверу
соответствующий режим записи. `NetStream.Publish.Start` подтверждает приём.

```actionscript
var connection = new NetConnection();
var outgoing;
connection.onStatus = function(info) {
    if (info.code == "NetConnection.Connect.Success") {
        outgoing = new NetStream(connection);
        outgoing.attachVideo(Camera.get());
        outgoing.onStatus = function(report) {
            if (report.code == "NetStream.Publish.Start") {
                outgoing.send("ready", "camera");
            }
        };
        outgoing.publish("camera", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

В AVM1 кадры камеры до 1024 на 1024 пикселей кодируются как ключевые кадры
ScreenVideo с меткой времени от начала публикации. При заполненной очереди
кадры могут пропускаться. Для публикации одних данных достаточно `send()`,
а `--camera` и `attachVideo` можно опустить. `publish(false)` или `close()`
освобождает номер потока, сохраняя сессию приложения.

Чтобы добавить PCM моно, разрешите вход через `--microphone default` или
укажите имя устройства SDL. Перед публикацией передайте `Microphone.get()`
в `NetStream.attachAudio`, а камеру в `NetStream.attachVideo`. Обе дорожки
используют общие часы публикации. Вызов `attachAudio(null)` отключает этот
источник звука, сохраняя привязку камеры.
[Настройка Microphone](AVM1_MICROPHONE.ru.md) · [Настройка камеры](AVM1_CAMERA.ru.md) ·
[Тест публикации](../frontend/tests/rtmp_microphone.py)

### Передача через curl

Соберите плеер с `FVM_PLAYER_HTTP=ON` и `FVM_PLAYER_RTMP_LOOPBACK=ON`.
Вторая опция по умолчанию выключена. Нужна потокобезопасная библиотека
libcurl с RTMP. В выводе `flashvm_player --version` должно быть
`rtmp_loopback=yes`. Запустите исходный локальный SWF 8 с диска командой
`flashvm_player --async-loads --loads 2 movie.swf`. Фильм должен запросить
UseNetwork в FileAttributes.

```actionscript
var connection = new NetConnection();
connection.onStatus = function(info) {
    trace(info.code);
};
if (connection.connect("rtmp://127.0.0.1:19350/live")) {
    var stream = new NetStream(connection);
    screen.attachVideo(stream);
    stream.play("demo");
}
```

В этом режиме `connect()` подготавливает адрес, а следующий вызов `play()`
открывает передачу. До первого воспроизводимого пакета FLV от сервера
`isConnected` равен false. Первый принятый пакет вызывает
`NetConnection.Connect.Success`. Отказ или ошибка при запуске дают
`NetConnection.Connect.Failed`. При успешном завершении передачи приходит
`NetConnection.Connect.Closed`, а поток проигрывает остаток буфера.
Каждое соединение ведёт одну передачу одновременно и принимает новый
`play()` по окончании предыдущей. Повторный `play()` на том же потоке
завершает подтверждённую передачу. Обработчик закрытия выполняется до
постановки нового запроса в очередь.

По умолчанию разрешён числовой адрес `127.0.0.1`. Для доступа к другому
приложению укажите его точный адрес при запуске локального фильма.

```sh
flashvm_player --async-loads --loads 2 --rtmp-endpoint rtmp://media.example:1935/live movie.swf
```

Передайте тот же адрес в `connect()` внутри SWF. Параметр принимает имя DNS
либо IPv4 и заменяет допуск loopback для этого запуска. Сохраняются условия
для источника, флага UseNetwork и исходного корня с диска. Укажите порт TCP
от 1024 до 65535 и по одному имени приложения и потока. Имя содержит до
127 байтов из букв ASCII,
цифр, точки, подчёркивания и дефиса. Рабочий поток не использует прокси или
переадресацию. Предел входного FLV составляет 16 МиБ. Бюджеты CURL на
подключение и всю передачу составляют 10 и 30 секунд. Отмена
кооперативная. Транспорт может завершить текущую операцию до выхода из
рабочего потока. Как и для FLV по HTTP, поток RTMP должен использовать
доступный в плеере кодек.

[Допуск loopback](FVM_AVM1_ENABLE_LOCAL_RTMP.ru.md) · [API точного адреса](FVM_AVM1_ENABLE_RTMP_ENDPOINT.ru.md) ·
[Рабочий поток](../frontend/common/rtmp.c) · [Проверка с FFmpeg](../frontend/tests/rtmp_loopback.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `FVM_AVM1_DATA_COMPLETE` | macro / define | [include/flashvm/avm1_data.h:14](../include/flashvm/avm1_data.h#L14) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:22](../include/flashvm/avm1_data.h#L22) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:81](../include/flashvm/avm1_data.h#L81) |
<!-- source-links:end -->
