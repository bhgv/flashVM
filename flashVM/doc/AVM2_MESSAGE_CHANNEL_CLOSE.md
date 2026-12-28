# MessageChannel.close

[Русский](AVM2_MESSAGE_CHANNEL_CLOSE.ru.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.md) · [Worker](AVM2_STANDARD_WORKERS.md) · [Source / Исходник](../src/avm2/standard_message_queue.cpp)

FP11.4 / SWF17.

```actionscript
close():void
```

Either endpoint may close. Idempotent. Nonempty queue becomes closing, then closed on last read; an empty queue closes immediately. Further sends fail. Retired receiver discards messages; retired sender allows drain.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
