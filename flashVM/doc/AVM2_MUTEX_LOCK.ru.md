# flash.concurrent.Mutex.lock()

[English](AVM2_MUTEX_LOCK.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function lock():void
```

Без параметров и результата. Захватывает получателя в порядке FIFO либо увеличивает глубину, если вызывающий уже владеет им. Может блокировать; отмена, нативная ошибка ожидания и первичный предел 15 с прерывают ожидание. Переполнение — IllegalOperationError. Каждому успешному захвату соответствует unlock().

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
m.lock();
try { /* защищённая работа */ } finally { m.unlock(); }
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
