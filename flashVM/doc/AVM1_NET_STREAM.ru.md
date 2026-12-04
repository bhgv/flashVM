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

Приложение настраивает приёмник через [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L78),
закрепляет получателя запроса и передаёт сырое тело FLV через
[`fvm_avm1_data_update`](../include/flashvm/avm1_data.h#L123) с фазой [`FVM_AVM1_DATA_COMPLETE`](../include/flashvm/avm1_data.h#L14) и исходным
serial на том же потоке. Тело заимствовано на время вызова. VM владеет
своей копией. Если указан флаг [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L20), приложение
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
ScreenVideo v2, AAC и монофонический Nellymoser при наличии декодеров в SDK.
Специальные коды Nellymoser задают частоту 8 или 16 кГц без учёта поля
SoundRate. Общий код использует частоту из дескриптора. В одном теге
Nellymoser не более 32 полных блоков по 64 байта.
Видеодорожка начинается ключевым кадром. Звуковая дорожка FLV может
проигрываться без связи с Video. При воспроизводимом видео неподдерживаемые
звуковые теги пропускаются. Для звука нужен PCM-выход хоста. Пауза и перемотка
останавливают нативный голос и планируют вывод с новой позиции. Устройство
может завершить вывод уже смешанных сэмплов.

Каждый поток хранит до 16 МиБ входных байтов и до 16 МиБ декодированного
звука в пределах установленного бюджета. Поток поддерживает до 65 535
видеопакетов, восемь декодируемых кадров на опрос и шестнадцать связанных
Video. Одна порция PCM содержит до 250 мс, а до завершения загрузки —
до 100 мс. Публикация, привязка звука к MovieClip и камера выходят за
рамки этого способа воспроизведения.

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
[Запись и сверка трассы](../frontend/tests/netstream_reference.py) ·
[Справочник ActionScript 2.0](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html) ·
[Архив Windows-плееров](https://archive.org/details/standaloneflashplayers)

[Привязка классов](../src/standard/connection/net_stream_class.cpp) ·
[Воспроизведение](../src/standard/connection/net_stream_playback.cpp) ·
[Индекс пакетов FLV](../src/standard/connection/flv_playback.cpp) ·
[Проверка воспроизведения](../tests/avm1_net_stream.cpp) · [Проверка звука](../tests/avm1_flv_audio.cpp) · [Декодирование FLV ADPCM](../src/standard/connection/flv_audio_pcm.cpp) · [Декодирование Nellymoser](../src/standard/connection/flv_audio_nellymoser.cpp)

## Приём из локального приложения RTMP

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
`play()` по окончании предыдущей.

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
доступный в плеере кодек. Постоянные командные соединения, подписки,
серверные сообщения, публикация, RTMPS и адреса IPv6 остаются открытыми.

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
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:20](../include/flashvm/avm1_data.h#L20) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:123](../include/flashvm/avm1_data.h#L123) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:78](../include/flashvm/avm1_data.h#L78) |
<!-- source-links:end -->
