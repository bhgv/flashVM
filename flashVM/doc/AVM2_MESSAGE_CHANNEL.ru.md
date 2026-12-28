# Стандартный AS3 MessageChannel (FP11.4)

[English](AVM2_MESSAGE_CHANNEL.md) · [Группа Worker](AVM2_STANDARD_WORKERS.ru.md) · [R23](SWF13_3D_ROADMAP.ru.md)

Канал переносит отделённые сообщения между двумя стандартными Worker одной
нативной группы. Это не канал расширения FlashVM и не соединение произвольных
процессов. Контексты получают собственные удерживаемые представления одного
стабильного ID канала. Допуск FP11.4/SWF17 проверяется также для захваченных
вызовов и старых вызывающих.

| Трейт | Контракт |
| --- | --- |
| Worker.[createMessageChannel](AVM2_WORKER_CREATE_CHANNEL.ru.md) | Создать направленный канал от объекта вызова к заданному Worker. |
| MessageChannel.[send](AVM2_MESSAGE_CHANNEL_SEND.ru.md), [receive](AVM2_MESSAGE_CHANNEL_RECEIVE.ru.md), [close](AVM2_MESSAGE_CHANNEL_CLOSE.ru.md) | Ограниченная FIFO, отменяемое ожидание, закрытие с дренированием. |
| MessageChannel.state, messageAvailable | Строка состояния и Boolean наличия пакетов, только чтение. |
| MessageChannelState.OPEN, CLOSING, CLOSED | Неизменяемые строки `open`, `closing`, `closed`. |
| Event.CHANNEL_MESSAGE, CHANNEL_STATE | `channelMessage` у получателя, `channelState` у концов; доставка при опросе. |

Прямая конструкция запрещена. Посылает отправитель, читает получатель, закрыть
может любой конец. Первичный Worker может создать канал между различными
членами группы; дочерний — с собственным участием. Петли на самого себя
и каналы с завершённым концом отклоняются.

## Транспорт

Примитивы сохраняют типы и строки с длиной, включая NUL. Остальные допустимые
значения используют существующий AMF3 без гостевых callback: простые объекты,
плотные/ассоциативные Array, Date, обычные ByteArray, поддержанные
Vector/Dictionary, ссылки и циклы внутри пакета. Чтение восстанавливает новый
граф в куче получателя, а не разделяет кучу отправителя. Прямой MessageChannel
кодируется стабильным ID группы вне AMF3; повторная передача разрешается в тот
же локальный объект. Общие свойства Worker используют тот же транспорт.
Прямые [shareable ByteArray](AVM2_BYTE_ARRAY_SHAREABLE.ru.md) передаются по ID слота группы (FP11.5); вложенные ByteArray копируются AMF. Вложенные токены каналов, Worker-объекты,
externalizable/aliased экземпляры и произвольные нативные ресурсы не
поддерживаются. Гостевые сериализаторы и callback не запускаются.

До 64 ID каналов на группу без повторного использования и 64 пакетов на FIFO.
Строка или AMF3-пакет ограничен 65536 байт; общий лимит удержания учитывает
логические байты пакетов, копии SWF и общие свойства. Метаданные/временные
выделения кодека ограничены отдельно числом записей и бюджетами контекста.
Переполнение при обычном send или исчерпание памяти — OUT_OF_MEMORY.
Положительный queueLimit ждёт до размера очереди меньше min(queueLimit,64);
принимаются положительные целые и -1. Первичное ожидание ограничено 15 с.
Ожидания потомка проверяют отмену и завершение концов; условное ожидание
освобождает мьютекс. Гостевые callback, кодирование/декодирование и join
не удерживают lock группы.

Close запрещает отправку, но уже находящиеся пакеты читаются по FIFO.
Receive после полного закрытия выдаёт ошибку; пустая открытая очередь при
неблокирующем чтении — null. Ошибка декодирования потребляет извлечённый пакет.
При завершении отправителя канал закрывается после чтения, при завершении
получателя очередь удаляется. Уведомления доставляются вне lock, одно
уведомление о сообщении на канал за опрос, до 64 ожидающих; более крупные
серии объединяются. Переходы фаз также могут объединяться. Если сообщение
уже прочитано напрямую, уведомление может остаться, поэтому обработчик проверяет
messageAvailable. Замена/удаление группы отменяет ожидания до join. Историческая
точность ID ошибок, времени, полный AMF и проверка на реальных устройствах открыты.

## Пример

Первичный SWF с загруженным SWF потока в swfBytes:

```actionscript
import flash.system.Worker;
import flash.system.WorkerDomain;
import flash.system.MessageChannel;
import flash.events.Event;

var worker:Worker = WorkerDomain.current.createWorker(swfBytes);
var request:MessageChannel = Worker.current.createMessageChannel(worker);
var reply:MessageChannel = worker.createMessageChannel(Worker.current);
worker.setSharedProperty("request", request);
worker.setSharedProperty("reply", reply);
reply.addEventListener(Event.CHANNEL_MESSAGE, function(e:Event):void {
    while (reply.messageAvailable) trace(reply.receive());
});
worker.start();
request.send({answer: 42});
```

Инициализация дочернего SWF:

```actionscript
var request:MessageChannel = Worker.current.getSharedProperty("request");
var reply:MessageChannel = Worker.current.getSharedProperty("reply");
reply.send(request.receive(true));
reply.close();
```

[Регрессия ABC](../tests/avm2_standard_workers.cpp): реальные потоки Worker,
интерпретатор и JIT. [ID/события](../src/avm2/standard_message_channel.cpp) ·
[FIFO](../src/avm2/standard_message_queue.cpp) · [Кодек пакетов](../src/avm2/standard_worker_packet.cpp) ·
[Публичная справка](https://airsdk.dev/reference/actionscript/3.0/flash/system/MessageChannel.html).
