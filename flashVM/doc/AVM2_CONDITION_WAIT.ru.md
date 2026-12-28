# flash.concurrent.Condition.wait(timeout)

[English](AVM2_CONDITION_WAIT.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function wait(timeout:Number = -1):Boolean
```

Требует владения связанным Mutex. timeout в миллисекундах: -1 — без явного тайм-аута, 0 — немедленная проверка, поддерживаются конечные значения до 2147483647; другие — ArgumentError. Атомарно освобождает все уровни, ставит в очередь, ждёт уведомления или истечения времени, затем захватывает FIFO и восстанавливает глубину. true при явном тайм-ауте, false при уведомлении. Жёсткий предел первичного 15 с включает повторный захват; отмена или нативная ошибка может оставить mutex без владения вызывающего. Чужой владелец — IllegalOperationError.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
m.lock();
var expired:Boolean = changed.wait(50);
m.unlock();
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
