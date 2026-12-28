# flash.concurrent.Condition.notifyAll()

[English](AVM2_CONDITION_NOTIFY_ALL.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function notifyAll():void
```

Без параметров и результата. Вызывающий должен владеть связанным Mutex. Переносит всех текущих допустимых ожидающих в FIFO mutex в исходном порядке. Не отпускает владение, не ожидает и не сохраняет уведомления для будущих ожидающих. Чужой владелец — IllegalOperationError.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
m.lock();
changed.notifyAll();
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
