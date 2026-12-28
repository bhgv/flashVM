# MessageChannel.send

[Русский](AVM2_MESSAGE_CHANNEL_SEND.ru.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.md) · [Worker](AVM2_STANDARD_WORKERS.md) · [Source / Исходник](../src/avm2/standard_message_queue.cpp)

FP11.4 / SWF17.

```actionscript
send(arg:*, queueLimit:int = -1):void
```

Sender only. Encode a detached packet and append to FIFO. -1 does not wait on a full queue (OUT_OF_MEMORY); a positive integral limit blocks cooperatively below min(limit,64). Closed/closing raises IllegalOperationError. Budget failures do not append a packet.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
