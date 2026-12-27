# Прогрессивное воспроизведение AVC из ActionScript 3

[English](README.md) · [Архитектура NetStream](../../../doc/AVM1_NET_STREAM.ru.md) · [Руководство AVC](../../../doc/FLV_AVC_PLAYBACK.ru.md)

Обычные объекты `NetConnection`, `NetStream` и `Video` воспроизводят
локальный FLV с H.264 (AVC). Владелец передаёт байты через существующий
обработчик запроса данных. Интерпретатор и JIT используют один нативный путь,
без запуска стороннего проигрывателя.

## Сборка и запуск

Инициализируйте закреплённые исходники FFmpeg из корня репозитория:

```sh
git submodule update --init external/ffmpeg/upstream
mkdir -p build/avc-tutorial
cd build/avc-tutorial
cmake ../../flashVM -DFVM_DEFS_FILE="$PWD/../../flashVM/cmake/profiles/player-media.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_ENABLE_STYXRPC=OFF
cmake --build . --target flashvm_tests_avm2_avc_playback
```

Нужны также Python 3, Java и закреплённая копия ASC
(её подготавливает [скрипт исходных тестов](../../../tests/fixtures/avm2/swf10/prepare_asc.py)).
Консольная утилита FFmpeg с `libx264` создаёт двенадцать оригинальных
цветных кадров с B-кадрами во временном каталоге. Утилита служит только
*кодировщиком теста*: VM работает с собственным закреплённым SDK.

Из каталога сборки (подставьте фактический путь к ASC):

```sh
python3 ../../flashVM/tests/fixtures/avc/run_generated.py \
  --ffmpeg ffmpeg --mode MEDIA --runner ./flashvm_tests_avm2_avc_playback \
  --asc /path/to/ruffle-asc \
  --source ../../flashVM/examples/actionscript/swf10_avc_playback/AVCPlaybackMovie.as
```

Ожидаемая трасса каждого прогона интерпретатора/JIT:

```text
request
start 7
stop 12 32 32
```

Обвязка передаёт часть ответа, удерживает позицию у края буфера,
затем передаёт полный ответ, проверяет цвет последнего показанного кадра
и счётчики нативного исполнения. SWF и FLV создаются из исходников только
временно и не коммитятся. Профиль MEDIA требует действительного декодера H.264,
NO_MEDIA явно отклоняет этот кодек.

## Разбор кода

[AVCPlaybackMovie.as](AVCPlaybackMovie.as) удерживает соединение, поток и
Video в документе. `connect(null)` выбирает локальное воспроизведение;
URL и поставщик владельца задают источник байтов. `bufferTime=0.1`
запрашивает 100 мс буферизации, но не гарантирует задержку устройства вывода.
`attachNetStream` связывает поверхность, `NetStatusEvent.NET_STATUS`
сообщает об открытии, конце либо ошибке. Опрос выполняет владелец,
скрипт не читает внутренние указатели декодера.

| API | Назначение |
| --- | --- |
| `NetConnection.connect(null)`, `NetStream.play` | Выбор источника и запрос последовательных байтов. [Нативный поток](../../../src/standard/connection/net_stream.cpp) |
| `NetStream.bufferTime`, `bufferLength`, `seek` | Буфер и позиция в секундах. [Временная семантика](../../../src/standard/connection/net_stream_playback.cpp) |
| `NetStream.videoCodec`, `decodedFrames` | Кодек FLV 7 и число успешно декодированных кадров. [Привязки AS3](../../../src/avm2/library_connections.cpp), [счётчики](../../../src/avm2/library_net_options.cpp) |
| `Video.attachNetStream`, `videoWidth`, `videoHeight` | Привязка кадров и их размеры. [Реализация](../../../src/avm2/library_video.cpp) |
| [`fvm_avm1_set_data_request_ex`](../../../include/flashvm/avm1_data.h#L81), [`fvm_avm1_data_update`](../../../include/flashvm/avm1_data.h#L137) | Хост передаёт заимствованные порции и полный ответ; FlashVM владеет копией. |
| [`fvm_avm1_poll_connections`](../../../include/flashvm/avm1_connections.h#L51) | Опрос в потоке-владельце VM и передача асинхронных событий. |

Смена конфигурации AVC в потоке, адаптивный источник и аппаратная
временная синхронизация аудио/видео этой проверкой не охватываются.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../../../include/flashvm/avm1_data.h#L137) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../../../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:81](../../../include/flashvm/avm1_data.h#L81) |
<!-- source-links:end -->
