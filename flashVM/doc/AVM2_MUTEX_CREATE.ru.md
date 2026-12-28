# flash.concurrent.Mutex()

[English](AVM2_MUTEX_CREATE.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function Mutex()
```

Создаёт свободный рекурсивный Mutex текущей группы. Без параметров. Возвращает новый локальный объект; нативный ID зарезервирован до удаления группы. При исчерпании реестра — ошибка выделения; отдельная задача расширения не создаёт стандартную группу.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
import flash.concurrent.Mutex;
var m:Mutex = new Mutex();
```

[Source / Исходник](../src/avm2/standard_sync.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
