# flash.concurrent.Condition(mutex)

[English](AVM2_CONDITION_CREATE.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function Condition(mutex:Mutex)
```

Создаёт новое условие, связанное с mutex: точным живым локальным объектом той же группы Worker. Возвращает новый локальный объект; нативная запись живёт до удаления группы. Неверный тип/связь — ArgumentError; исчерпание реестра — ошибка выделения. Не блокирует.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
import flash.concurrent.Condition;
var changed:Condition = new Condition(m);
```

[Source / Исходник](../src/avm2/standard_sync.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
