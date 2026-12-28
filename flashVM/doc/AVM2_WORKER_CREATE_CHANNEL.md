# Worker.createMessageChannel

[Русский](AVM2_WORKER_CREATE_CHANNEL.ru.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.md) · [Worker](AVM2_STANDARD_WORKERS.md) · [Source / Исходник](../src/avm2/standard_message_channel.cpp)

FP11.4 / SWF17.

```actionscript
createMessageChannel(receiver:Worker):MessageChannel
```

Create an open directional channel from this Worker to receiver, without launching either endpoint. Distinct live group identities only. 64 stable IDs/group; cap reports OUT_OF_MEMORY. The result is a pinned local facade. Pass it to a child with setSharedProperty.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
