# MessageChannel.receive

[English](AVM2_MESSAGE_CHANNEL_RECEIVE.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.ru.md) · [Worker](AVM2_STANDARD_WORKERS.ru.md) · [Source / Исходник](../src/avm2/standard_message_queue.cpp)

FP11.4 / SWF17.

```actionscript
receive(blockUntilReceived:Boolean = false):*
```

Только получатель. Извлекает первый пакет и восстанавливает его в локальной куче. Пустая открытая очередь при неблокирующем вызове даёт null; ожидание прерывается данными, закрытием либо отменой. Полностью закрытый канал — IllegalOperationError. Ошибка декодирования потребляет пакет.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
