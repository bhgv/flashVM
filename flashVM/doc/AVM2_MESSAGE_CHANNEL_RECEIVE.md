# MessageChannel.receive

[Русский](AVM2_MESSAGE_CHANNEL_RECEIVE.ru.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.md) · [Worker](AVM2_STANDARD_WORKERS.md) · [Source / Исходник](../src/avm2/standard_message_queue.cpp)

FP11.4 / SWF17.

```actionscript
receive(blockUntilReceived:Boolean = false):*
```

Receiver only. Pop the oldest queued packet and reconstruct it in the local heap. An empty open nonblocking queue returns null; a blocked receive wakes for data, close or cancellation. Fully closed raises IllegalOperationError. Decode failure consumes the packet.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
