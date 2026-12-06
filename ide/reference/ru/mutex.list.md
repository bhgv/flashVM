# mutex.list

[English](../en/mutex.list.md)

Перечислить оболочки мьютексов, существующие в текущем контексте.

## Синтаксис

```actionscript
mutex.list():Object
```

## Результат и ошибки

Возвращает индексированный объект с `length`. В список могут попасть недостижимые оболочки, ожидающие сборки. Пока результат хранится, его элементы достижимы. Список относится к текущему контексту.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Новый мьютекс присутствует, поэтому число элементов положительно.

```actionscript
var guard = mutex.new();
var locks = mutex.list();
trace(!!locks.length);
guard.close();
```

[mutex.new](mutex.new.md) · [Mutex.origin](types/Mutex.origin.md) · [Руководство по реализации](../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
