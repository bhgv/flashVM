# flash.concurrent.Condition.notify()

[English](AVM2_CONDITION_NOTIFY.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function notify():void
```

Без параметров и результата. Вызывающий должен владеть связанным Mutex. Переносит первого текущего ожидающего в FIFO захвата mutex, пропуская отменённых; при пустой очереди эффекта нет. Не освобождает владение и не блокирует. Чужой владелец — IllegalOperationError.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
m.lock();
changed.notify();
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
