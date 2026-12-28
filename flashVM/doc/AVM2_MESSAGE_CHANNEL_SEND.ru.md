# MessageChannel.send

[English](AVM2_MESSAGE_CHANNEL_SEND.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.ru.md) · [Worker](AVM2_STANDARD_WORKERS.ru.md) · [Source / Исходник](../src/avm2/standard_message_queue.cpp)

FP11.4 / SWF17.

```actionscript
send(arg:*, queueLimit:int = -1):void
```

Только отправитель. Кодирует отделённый пакет и помещает в FIFO. -1 не ждёт при переполнении (OUT_OF_MEMORY); положительный целый лимит ждёт до размера меньше min(limit,64). Закрытый/закрывающийся канал — IllegalOperationError. Ошибка бюджета не добавляет пакет.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
