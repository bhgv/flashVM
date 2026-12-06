# Thread.id

[English](../../en/types/Thread.id.md)

Прочитать ID контекста, зарезервированный для потока при создании объекта.

## Синтаксис

```actionscript
job.id:Number
```

## Результат и ошибки

Целое число только для чтения. Доступно до [start](Thread.start.md) и совпадает со значением [thread.id()](../thread.id.md) внутри потока. Действительно в пределах текущего процесса.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Thread](Thread.md) · [Thread.state](Thread.state.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
