# fvm_avm1_set_rtmp_transport

[English](FVM_AVM1_SET_RTMP_TRANSPORT.md) · [Воспроизведение RTMP](AVM1_NET_STREAM.ru.md)

Подключает транспорт хоста, который сохраняет соединение с приложением
RTMP между запусками потоков. Подключите `flashvm/avm1_rtmp.h` и свяжите
программу с FlashVM.

```c
FVM_Result fvm_avm1_set_rtmp_transport(FVM_Context *context,
    FVM_AVM1RTMPTransport transport, void *userdata);
```

Вызывайте в потоке владельца перед запуском корневого SWF. `context`
заимствован. `transport` синхронно ставит запрос в очередь. FlashVM
заимствует `userdata` до последнего вызова или уничтожения контекста.
Нулевой обработчик выбирает расширенный обработчик данных, если он задан.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) устанавливает привязку. [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) означает, что есть
открытая или открываемая сессия. Закройте её или отзовите разрешение перед
заменой. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает нулевой контекст, уничтожение или
сборку мусора. Установка обработчика сама по себе не запускает обмен.

Обработчик заимствует [`FVM_AVM1RTMPRequest`](../include/flashvm/avm1_rtmp.h#L52) на время вызова. Сессия имеет
ненулевой номер в пределах `context`. `play` задаёт попытку приёма,
публикации или номер вызова AMF0. `size` содержит число байтов `name`,
для строк без терминатора.

| `operation` | `play` | `name` | Работа хоста |
| --- | --- | --- | --- |
| [`FVM_AVM1_RTMP_CONNECT`](../include/flashvm/avm1_rtmp.h#L14) | 0 | Разрешённый адрес приложения | Открыть соединение с приложением. |
| [`FVM_AVM1_RTMP_PLAY`](../include/flashvm/avm1_rtmp.h#L15) | Ненулевой | Короткое имя потока | Создать поток приёма и запустить его. |
| [`FVM_AVM1_RTMP_PLAY_LIVE`](../include/flashvm/avm1_rtmp.h#L25) | Ненулевой | Короткое имя потока | Запросить прямой эфир с началом −1. Обычный PLAY использует −2 и разрешает запись как запасной вариант. |
| [`FVM_AVM1_RTMP_STOP`](../include/flashvm/avm1_rtmp.h#L16) | Ненулевой | Null | Отменить воспроизведение и освободить номер потока. |
| [`FVM_AVM1_RTMP_CLOSE`](../include/flashvm/avm1_rtmp.h#L17) | 0 | Null | Отменить сессию и освободить её потоки. |
| [`FVM_AVM1_RTMP_CALL`](../include/flashvm/avm1_rtmp.h#L18) | Номер вызова или 0 | Команда AMF0 | Отправить вызов приложения. Ноль выбирает односторонний вызов. |
| [`FVM_AVM1_RTMP_PUBLISH_LIVE`](../include/flashvm/avm1_rtmp.h#L19), [`FVM_AVM1_RTMP_PUBLISH_RECORD`](../include/flashvm/avm1_rtmp.h#L20), [`FVM_AVM1_RTMP_PUBLISH_APPEND`](../include/flashvm/avm1_rtmp.h#L21) | Ненулевой | Короткое имя потока | Создать поток и опубликовать его в выбранном режиме. |
| [`FVM_AVM1_RTMP_SEND_DATA`](../include/flashvm/avm1_rtmp.h#L22) | Ненулевой | Метка времени и данные AMF0 | Передать сообщение данных в активную публикацию. |
| [`FVM_AVM1_RTMP_SEND_VIDEO`](../include/flashvm/avm1_rtmp.h#L23) | Ненулевой | Метка времени и данные видеотега FLV | Передать кадр в активную публикацию. |
| [`FVM_AVM1_RTMP_SEND_AUDIO`](../include/flashvm/avm1_rtmp.h#L24) | Ненулевой | Метка времени и данные звукового тега FLV | Передать блок PCM в активную публикацию. |
| [`FVM_AVM1_RTMP_STOP_AUDIO`](../include/flashvm/avm1_rtmp.h#L26) | Ненулевой | Null | Отбросить ожидающие пакеты звука и сохранить публикацию. |
| [`FVM_AVM1_RTMP_SEND_SHARED`](../include/flashvm/avm1_rtmp.h#L27) | 0 | SharedObject | Передать тело сообщения SharedObject (тип RTMP 19, номер потока сообщений 0). |

Исходящие данные, видео и звук начинаются с четырёх байтов метки времени в
миллисекундах от начала публикации, старшим байтом вперёд. Для CALL
копируйте полную команду AMF0. Номер внутри команды совпадает с `play`,
включая ноль. Для вызовов с ответом зарезервированы номера от
[`FVM_AVM1_RTMP_RPC_BASE`](../include/flashvm/avm1_rtmp.h#L46) до [`FVM_AVM1_RTMP_RPC_LAST`](../include/flashvm/avm1_rtmp.h#L47).

Скопируйте нужные рабочему потоку данные запроса до возврата. Верните
[`FVM_OK`](../include/flashvm/flashvm.h#L44) после постановки в очередь. Выполняйте операцию в рабочем потоке,
а события передавайте владельцу контекста. Обработчик постановки в очередь
не ждёт сеть и не вызывает VM. Остановка и закрытие возможны при сборке
мусора и уничтожении контекста. Сразу аннулируйте эти номера в очереди
хоста, чтобы отбросить запоздавшие результаты. Обработчик не владеет
объектами VM и не закрепляет контекст.

API доступен в ядре. Настольная реализация Linux требует сборки с librtmp.
После установки обработчика вызовите [`fvm_avm1_enable_local_rtmp`](FVM_AVM1_ENABLE_LOCAL_RTMP.ru.md),
чтобы разрешить loopback выбранному корню с диска.
[Настольный адаптер](../frontend/common/player_impl/navigation_bindings.inc)
подключает транспорт перед выдачей разрешения и доставляет результаты
через [`fvm_avm1_rtmp_update`](FVM_AVM1_RTMP_UPDATE.ru.md).
[Реализация](../src/standard/connection/rtmp_session.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_enable_local_rtmp` | function | [include/flashvm/avm1_data.h:90](../include/flashvm/avm1_data.h#L90) |
| `FVM_AVM1_RTMP_CALL` | macro / define | [include/flashvm/avm1_rtmp.h:18](../include/flashvm/avm1_rtmp.h#L18) |
| `FVM_AVM1_RTMP_CLOSE` | macro / define | [include/flashvm/avm1_rtmp.h:17](../include/flashvm/avm1_rtmp.h#L17) |
| `FVM_AVM1_RTMP_CONNECT` | macro / define | [include/flashvm/avm1_rtmp.h:14](../include/flashvm/avm1_rtmp.h#L14) |
| `FVM_AVM1_RTMP_PLAY` | macro / define | [include/flashvm/avm1_rtmp.h:15](../include/flashvm/avm1_rtmp.h#L15) |
| `FVM_AVM1_RTMP_PLAY_LIVE` | macro / define | [include/flashvm/avm1_rtmp.h:25](../include/flashvm/avm1_rtmp.h#L25) |
| `FVM_AVM1_RTMP_PUBLISH_APPEND` | macro / define | [include/flashvm/avm1_rtmp.h:21](../include/flashvm/avm1_rtmp.h#L21) |
| `FVM_AVM1_RTMP_PUBLISH_LIVE` | macro / define | [include/flashvm/avm1_rtmp.h:19](../include/flashvm/avm1_rtmp.h#L19) |
| `FVM_AVM1_RTMP_PUBLISH_RECORD` | macro / define | [include/flashvm/avm1_rtmp.h:20](../include/flashvm/avm1_rtmp.h#L20) |
| `FVM_AVM1_RTMP_RPC_BASE` | macro / define | [include/flashvm/avm1_rtmp.h:46](../include/flashvm/avm1_rtmp.h#L46) |
| `FVM_AVM1_RTMP_RPC_LAST` | macro / define | [include/flashvm/avm1_rtmp.h:47](../include/flashvm/avm1_rtmp.h#L47) |
| `FVM_AVM1_RTMP_SEND_AUDIO` | macro / define | [include/flashvm/avm1_rtmp.h:24](../include/flashvm/avm1_rtmp.h#L24) |
| `FVM_AVM1_RTMP_SEND_DATA` | macro / define | [include/flashvm/avm1_rtmp.h:22](../include/flashvm/avm1_rtmp.h#L22) |
| `FVM_AVM1_RTMP_SEND_SHARED` | macro / define | [include/flashvm/avm1_rtmp.h:27](../include/flashvm/avm1_rtmp.h#L27) |
| `FVM_AVM1_RTMP_SEND_VIDEO` | macro / define | [include/flashvm/avm1_rtmp.h:23](../include/flashvm/avm1_rtmp.h#L23) |
| `FVM_AVM1_RTMP_STOP` | macro / define | [include/flashvm/avm1_rtmp.h:16](../include/flashvm/avm1_rtmp.h#L16) |
| `FVM_AVM1_RTMP_STOP_AUDIO` | macro / define | [include/flashvm/avm1_rtmp.h:26](../include/flashvm/avm1_rtmp.h#L26) |
| `fvm_avm1_rtmp_update` | function | [include/flashvm/avm1_rtmp.h:84](../include/flashvm/avm1_rtmp.h#L84) |
| `fvm_avm1_set_rtmp_transport` | function | [include/flashvm/avm1_rtmp.h:75](../include/flashvm/avm1_rtmp.h#L75) |
| `FVM_AVM1RTMPRequest` | struct | [include/flashvm/avm1_rtmp.h:52](../include/flashvm/avm1_rtmp.h#L52) |
| `FVM_AVM1RTMPTransport` | callback typedef | [include/flashvm/avm1_rtmp.h:68](../include/flashvm/avm1_rtmp.h#L68) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
