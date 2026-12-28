# flash.concurrent.Mutex.unlock()

[English](AVM2_MUTEX_UNLOCK.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function unlock():void
```

Без параметров и результата. Только владеющий worker уменьшает глубину. При нуле владение освобождается, ожидающие пробуждаются; следующим захватывает самый ранний допустимый. Чужой владелец — IllegalOperationError. Не блокирует.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
m.lock();
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
