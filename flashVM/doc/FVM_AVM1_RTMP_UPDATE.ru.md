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
события потока передайте номер соответствующего запроса приёма.

| `event` | Область | Значение |
| --- | --- | --- |
| [`FVM_AVM1_RTMP_OPENED`](../include/flashvm/avm1_rtmp.h#L19) | Сессия | Сервер принял соединение с приложением. |
| [`FVM_AVM1_RTMP_CONNECT_FAILED`](../include/flashvm/avm1_rtmp.h#L20) | Сессия | Соединение с приложением не открылось. |
| [`FVM_AVM1_RTMP_CLOSED`](../include/flashvm/avm1_rtmp.h#L21) | Сессия | Транспорт потерял открытое соединение. |
| [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L22) | Поток | Очередная непрерывная часть FLV, начиная с его заголовка. |
| [`FVM_AVM1_RTMP_EOF`](../include/flashvm/avm1_rtmp.h#L23) | Поток | Сервер закончил передачу, соединение готово принять следующий запрос. |
| [`FVM_AVM1_RTMP_PLAY_FAILED`](../include/flashvm/avm1_rtmp.h#L24) | Поток | Передача не удалась, соединение с приложением сохранилось. |

Для [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L22) передайте ненулевой `bytes` и положительный
`size` в байтах. Для остальных событий передайте Null и ноль. Сообщите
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
| `FVM_AVM1_RTMP_CLOSED` | macro / define | [include/flashvm/avm1_rtmp.h:21](../include/flashvm/avm1_rtmp.h#L21) |
| `FVM_AVM1_RTMP_CONNECT_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:20](../include/flashvm/avm1_rtmp.h#L20) |
| `FVM_AVM1_RTMP_DATA` | macro / define | [include/flashvm/avm1_rtmp.h:22](../include/flashvm/avm1_rtmp.h#L22) |
| `FVM_AVM1_RTMP_EOF` | macro / define | [include/flashvm/avm1_rtmp.h:23](../include/flashvm/avm1_rtmp.h#L23) |
| `FVM_AVM1_RTMP_OPENED` | macro / define | [include/flashvm/avm1_rtmp.h:19](../include/flashvm/avm1_rtmp.h#L19) |
| `FVM_AVM1_RTMP_PLAY_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:24](../include/flashvm/avm1_rtmp.h#L24) |
| `fvm_avm1_rtmp_update` | function | [include/flashvm/avm1_rtmp.h:59](../include/flashvm/avm1_rtmp.h#L59) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
