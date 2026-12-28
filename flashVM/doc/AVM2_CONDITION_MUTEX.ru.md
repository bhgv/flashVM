# flash.concurrent.Condition.mutex

[English](AVM2_CONDITION_MUTEX.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function get mutex():Mutex
```

Свойство только для чтения без параметров. Возвращает тот же локальный объект связанного Mutex, при необходимости лениво создаёт и удерживает его. Не захватывает и не освобождает владение. Устаревший объект отклоняется; возможна ошибка выделения.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
trace(changed.mutex === m);
```

[Source / Исходник](../src/avm2/standard_sync.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
