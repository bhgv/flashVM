# thread.id

[English](../en/thread.id.md)

Прочитать идентификатор выполняемого контекста FlashVM.

## Синтаксис

```actionscript
thread.id():Number
```

## Результат и ошибки

Возвращает точно представимое целое число в пределах процесса, от `1` до `4294967295`. У разных контекстов свои ID. Сравните с [Thread.id](types/Thread.id.md), чтобы связать сообщения потока с его объектом.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

И у контекста ролика, и у рабочего потока сравнение даёт `true`.

```actionscript
trace(!!thread.id());
```

[Thread.id](types/Thread.id.md) · [thread.stopRequested](thread.stopRequested.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
