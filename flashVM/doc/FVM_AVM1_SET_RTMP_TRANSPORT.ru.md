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

Обработчик заимствует [`FVM_AVM1RTMPRequest`](../include/flashvm/avm1_rtmp.h#L29) на время вызова. Сессия имеет
ненулевой номер в пределах `context`. `play` задаёт одну попытку приёма.
`size` содержит число байтов `name` без терминатора.

| `operation` | `play` | `name` | Работа хоста |
| --- | --- | --- | --- |
| [`FVM_AVM1_RTMP_CONNECT`](../include/flashvm/avm1_rtmp.h#L14) | 0 | Разрешённый адрес приложения | Открыть соединение с приложением. |
| [`FVM_AVM1_RTMP_PLAY`](../include/flashvm/avm1_rtmp.h#L15) | Ненулевой | Короткое имя потока | Создать поток приёма и запустить его. |
| [`FVM_AVM1_RTMP_STOP`](../include/flashvm/avm1_rtmp.h#L16) | Ненулевой | Null | Отменить воспроизведение и освободить номер потока. |
| [`FVM_AVM1_RTMP_CLOSE`](../include/flashvm/avm1_rtmp.h#L17) | 0 | Null | Отменить сессию и освободить её потоки. |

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
| `fvm_avm1_enable_local_rtmp` | function | [include/flashvm/avm1_data.h:87](../include/flashvm/avm1_data.h#L87) |
| `FVM_AVM1_RTMP_CLOSE` | macro / define | [include/flashvm/avm1_rtmp.h:17](../include/flashvm/avm1_rtmp.h#L17) |
| `FVM_AVM1_RTMP_CONNECT` | macro / define | [include/flashvm/avm1_rtmp.h:14](../include/flashvm/avm1_rtmp.h#L14) |
| `FVM_AVM1_RTMP_PLAY` | macro / define | [include/flashvm/avm1_rtmp.h:15](../include/flashvm/avm1_rtmp.h#L15) |
| `FVM_AVM1_RTMP_STOP` | macro / define | [include/flashvm/avm1_rtmp.h:16](../include/flashvm/avm1_rtmp.h#L16) |
| `fvm_avm1_rtmp_update` | function | [include/flashvm/avm1_rtmp.h:59](../include/flashvm/avm1_rtmp.h#L59) |
| `fvm_avm1_set_rtmp_transport` | function | [include/flashvm/avm1_rtmp.h:52](../include/flashvm/avm1_rtmp.h#L52) |
| `FVM_AVM1RTMPRequest` | struct | [include/flashvm/avm1_rtmp.h:29](../include/flashvm/avm1_rtmp.h#L29) |
| `FVM_AVM1RTMPTransport` | callback typedef | [include/flashvm/avm1_rtmp.h:45](../include/flashvm/avm1_rtmp.h#L45) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
