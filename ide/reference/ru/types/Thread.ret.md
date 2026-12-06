# Thread.ret

[English](../../en/types/Thread.ret.md)

Прочитать результат потока без ожидания его присоединения.

## Синтаксис

```actionscript
job.ret():Object
```

## Результат и ошибки

Возвращает `undefined`, если поток ещё работает или вернул именно это значение. Случаи различает [state](Thread.state.md). Ошибка завершённого потока передаётся вызывающему. Повторное чтение декодированного объекта возвращает тот же объект в контексте вызывающего.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

[Thread.join](Thread.join.md) · [thread.run](../thread.run.md) · [Руководство по реализации](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../../flashVM/src/capi/extensions_c.cpp)
