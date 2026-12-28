# flash.concurrent.Mutex.tryLock()

[English](AVM2_MUTEX_TRY_LOCK.md) · [Обзор синхронизации](AVM2_STANDARD_SYNC.ru.md)

```actionscript
public function tryLock():Boolean
```

Без параметров. true при захвате или рекурсивном захвате; false, если мешает другой владелец или более ранний ожидающий. Не блокирует. Переполнение — IllegalOperationError; отмена прерывает операцию. Один unlock на каждый true.

Доступно в профиле FP11.5 (SWF18+) стандартной группы. Linux x86-64: проверены интерпретатор и JIT. В примере используются локальные Mutex `m` и Condition `changed`, если не создаются здесь. Исторические номера ошибок и другие платформы открыты.

```actionscript
if (m.tryLock()) {
    try { /* защищённая работа */ } finally { m.unlock(); }
}
```

[Source / Исходник](../src/avm2/standard_sync_wait.cpp) · [ABC test](../tests/avm2_standard_sync.cpp).
