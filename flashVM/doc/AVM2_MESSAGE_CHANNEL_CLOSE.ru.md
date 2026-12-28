# MessageChannel.close

[English](AVM2_MESSAGE_CHANNEL_CLOSE.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.ru.md) · [Worker](AVM2_STANDARD_WORKERS.ru.md) · [Source / Исходник](../src/avm2/standard_message_queue.cpp)

FP11.4 / SWF17.

```actionscript
close():void
```

Любой конец может закрыть канал. Повторный вызов безопасен. Непустая очередь переходит в closing, после последнего чтения — в closed; пустая закрывается сразу. Новые отправки запрещены. Завершение получателя удаляет сообщения, отправителя — разрешает дочитать.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
