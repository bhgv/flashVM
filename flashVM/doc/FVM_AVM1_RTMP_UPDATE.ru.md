# fvm_avm1_rtmp_update

[English](FVM_AVM1_RTMP_UPDATE.md) · [Настройка транспорта](FVM_AVM1_SET_RTMP_TRANSPORT.ru.md) · [Воспроизведение RTMP](AVM1_NET_STREAM.ru.md)

Доставляет событие постоянного приёмника RTMP. Подключите
`flashvm/avm1_rtmp.h` и свяжите программу с FlashVM.

```c
FVM_Result fvm_avm1_rtmp_update(FVM_Context *context, unsigned long session,
    unsigned long play, unsigned int event, const void *bytes, size_t size);
```

Вызывайте в потоке владельца вне обработчика транспорта. `context` и
`bytes` заимствованы на время вызова. Поместите результаты рабочих потоков
в очередь владельца и храните память до возврата из функции. `session` —
ненулевой номер из запроса. Для события сессии `play` равен нулю, для
события потока передайте номер запроса приёма или публикации, а для
ответа — номер соответствующего вызова.

| `event` | Область | Значение |
| --- | --- | --- |
| [`FVM_AVM1_RTMP_OPENED`](../include/flashvm/avm1_rtmp.h#L27) | Сессия | Сервер принял соединение с приложением. |
| [`FVM_AVM1_RTMP_CONNECT_FAILED`](../include/flashvm/avm1_rtmp.h#L28) | Сессия | Соединение с приложением не открылось. |
| [`FVM_AVM1_RTMP_CLOSED`](../include/flashvm/avm1_rtmp.h#L29) | Сессия | Транспорт потерял открытое соединение. |
| [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L30) | Поток | Очередная непрерывная часть FLV, начиная с его заголовка. |
| [`FVM_AVM1_RTMP_EOF`](../include/flashvm/avm1_rtmp.h#L31) | Поток | Сервер закончил передачу, соединение готово принять следующий запрос. |
| [`FVM_AVM1_RTMP_PLAY_FAILED`](../include/flashvm/avm1_rtmp.h#L32) | Поток | Передача не удалась, соединение с приложением сохранилось. |
| [`FVM_AVM1_RTMP_CALL_RESULT`](../include/flashvm/avm1_rtmp.h#L33) или [`FVM_AVM1_RTMP_CALL_ERROR`](../include/flashvm/avm1_rtmp.h#L34) | Вызов | Завершить вызов и передать его результат получателю. |
| [`FVM_AVM1_RTMP_SUBSCRIBED`](../include/flashvm/avm1_rtmp.h#L35) или [`FVM_AVM1_RTMP_UNSUBSCRIBED`](../include/flashvm/avm1_rtmp.h#L36) | Сессия | Передать объект статуса подписки, полученный с сервера. |
| [`FVM_AVM1_RTMP_PUBLISH_STARTED`](../include/flashvm/avm1_rtmp.h#L37) | Публикация | Сервер принял поток публикации. |
| [`FVM_AVM1_RTMP_PUBLISH_FAILED`](../include/flashvm/avm1_rtmp.h#L38) или [`FVM_AVM1_RTMP_PUBLISH_BAD_NAME`](../include/flashvm/avm1_rtmp.h#L39) | Публикация | Сервер или транспорт отклонил публикацию. |

Для [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L30) передайте ненулевой `bytes` и положительный
`size` в байтах. Для ответов и подписки передайте значение AMF0 или Null
и ноль для undefined. Для ответа поле `play` содержит номер вызова.
Для событий с одним статусом передайте Null и ноль. Сообщите
об открытии сессии перед передачей медиа, сохраните порядок байтов и
завершите каждый оконченный поток одним итоговым событием. FlashVM
соблюдает пределы входа и декодирования FLV и освобождает заимствование
памяти при возврате. Отзыв разрешения и закрытие контекста аннулируют номера.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) означает, что событие обработано. При просроченном номере или
повторном открытии функция возвращает [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Такой результат
можно удалить из очереди. Неверные аргументы, нулевой контекст, уничтожение
и сборка мусора дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Ошибки выделения памяти и
обработчиков сценария передаются вызывающему коду. Функция может вызвать
обработчик состояния синхронно. Он может закрыть или открыть поток, поэтому
хост проверяет номера в очереди перед последующей доставкой.

[Цикл владельца](../frontend/linux/rtmp_sessions.c) передаёт результаты
в ядро и освобождает каждый элемент очереди после доставки.
[Реализация](../src/standard/connection/rtmp_session.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_RTMP_CALL_ERROR` | macro / define | [include/flashvm/avm1_rtmp.h:34](../include/flashvm/avm1_rtmp.h#L34) |
| `FVM_AVM1_RTMP_CALL_RESULT` | macro / define | [include/flashvm/avm1_rtmp.h:33](../include/flashvm/avm1_rtmp.h#L33) |
| `FVM_AVM1_RTMP_CLOSED` | macro / define | [include/flashvm/avm1_rtmp.h:29](../include/flashvm/avm1_rtmp.h#L29) |
| `FVM_AVM1_RTMP_CONNECT_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:28](../include/flashvm/avm1_rtmp.h#L28) |
| `FVM_AVM1_RTMP_DATA` | macro / define | [include/flashvm/avm1_rtmp.h:30](../include/flashvm/avm1_rtmp.h#L30) |
| `FVM_AVM1_RTMP_EOF` | macro / define | [include/flashvm/avm1_rtmp.h:31](../include/flashvm/avm1_rtmp.h#L31) |
| `FVM_AVM1_RTMP_OPENED` | macro / define | [include/flashvm/avm1_rtmp.h:27](../include/flashvm/avm1_rtmp.h#L27) |
| `FVM_AVM1_RTMP_PLAY_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:32](../include/flashvm/avm1_rtmp.h#L32) |
| `FVM_AVM1_RTMP_PUBLISH_BAD_NAME` | macro / define | [include/flashvm/avm1_rtmp.h:39](../include/flashvm/avm1_rtmp.h#L39) |
| `FVM_AVM1_RTMP_PUBLISH_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:38](../include/flashvm/avm1_rtmp.h#L38) |
| `FVM_AVM1_RTMP_PUBLISH_STARTED` | macro / define | [include/flashvm/avm1_rtmp.h:37](../include/flashvm/avm1_rtmp.h#L37) |
| `FVM_AVM1_RTMP_SUBSCRIBED` | macro / define | [include/flashvm/avm1_rtmp.h:35](../include/flashvm/avm1_rtmp.h#L35) |
| `FVM_AVM1_RTMP_UNSUBSCRIBED` | macro / define | [include/flashvm/avm1_rtmp.h:36](../include/flashvm/avm1_rtmp.h#L36) |
| `fvm_avm1_rtmp_update` | function | [include/flashvm/avm1_rtmp.h:80](../include/flashvm/avm1_rtmp.h#L80) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
