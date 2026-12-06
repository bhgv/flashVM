# AsyncTask.poll

[English](../en/AsyncTask.poll.md)

Прочитать состояние завершения отдельной задачи без ожидания.

## Синтаксис

```actionscript
task.poll():Object
```

## Результат и ошибки

Возвращает новый объект с полями `done:Boolean`, `status:Number` и `value`. До завершения `done=false`, статус `FVM_NOT_FOUND`, `value=undefined`. После завершения `done=true`, выдан итоговый статус, а при успехе — копия примитивного результата. Для уведомления без опроса используйте [onDone](AsyncTask.onDone.md).

## Доступность

Расширение FlashVM для AS1/AS2. Парный плеер подключает `Async`. При встраивании хост вызывает `fvm_async_install` и обслуживает очередь таймеров владельца.

## Пример

Если поток уже завершился, `done` может быть истинным. Перед чтением `value` проверьте `status`.

```actionscript
var task = asinc { return 42; };
var result = task.poll();
trace(result.done);
```

[AsyncTask](AsyncTask.md) · [Руководство по реализации](../../../flashVM/doc/ASINC_POLL.ru.md) · [Реализация](../../../flashVM/src/standard/async_tasks.cpp)
