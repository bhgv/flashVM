# mutex.new

[English](../en/mutex.new.md)

Создать свободный мьютекс в текущем контексте FlashVM.

## Синтаксис

```actionscript
mutex.new():Mutex
```

## Результат и ошибки

Возвращает локальную оболочку [Mutex](types/Mutex.md). Её можно передать как дескриптор в канале внутри процесса. Получатель создаёт свою оболочку для той же нативной блокировки. Мьютекс живёт, пока его удерживают владельцы и поставленные в очередь ссылки.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

У только что созданного мьютекса состояние `0`.

```actionscript
var guard = mutex.new();
trace(guard.state);
guard.close();
```

[Mutex.set](types/Mutex.set.md) · [mutex.list](mutex.list.md) · [Руководство по реализации](../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
