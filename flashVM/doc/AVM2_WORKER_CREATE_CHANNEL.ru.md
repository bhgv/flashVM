# Worker.createMessageChannel

[English](AVM2_WORKER_CREATE_CHANNEL.md) · [MessageChannel](AVM2_MESSAGE_CHANNEL.ru.md) · [Worker](AVM2_STANDARD_WORKERS.ru.md) · [Source / Исходник](../src/avm2/standard_message_channel.cpp)

FP11.4 / SWF17.

```actionscript
createMessageChannel(receiver:Worker):MessageChannel
```

Создаёт открытый направленный канал от данного Worker к receiver, не запуская потоки. Только различные живые ID одной группы. До 64 ID, при исчерпании OUT_OF_MEMORY. Результат — удерживаемый локальный объект. Для передачи потомку — setSharedProperty.

[Regression / Регрессия](../tests/avm2_standard_workers.cpp).
