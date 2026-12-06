# thread.stopRequested

[English](../en/thread.stopRequested.md)

Проверить, получил ли текущий поток запрос кооперативной остановки.

## Синтаксис

```actionscript
thread.stopRequested():Boolean
```

## Результат и ошибки

Возвращает `true` при ожидающем запросе остановки текущего потока и `false` в контексте без рабочего потока или запроса. Возвращается сразу. AVM1 также проверяет отмену на контрольных точках, поэтому задача может завершиться до вызова.

## Доступность

Расширение FlashVM для AS1/AS2. DisVM необязательна. При встраивании в C пространства имён потоков и каналов подключает `fvm_extensions_install`.

## Пример

Обычный контекст-владелец ролика выведет `false`.

```actionscript
trace(thread.stopRequested());
```

[Thread.stop](types/Thread.stop.md) · [AsyncTask.cancel](AsyncTask.cancel.md) · [Руководство по реализации](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.ru.md) · [Реализация](../../../flashVM/src/capi/extensions_c.cpp)
