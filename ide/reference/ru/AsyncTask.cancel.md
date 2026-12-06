# AsyncTask.cancel

[English](../en/AsyncTask.cancel.md)

Запросить остановку отдельной задачи на контрольной точке виртуальной машины.

## Синтаксис

```actionscript
task.cancel():Void
```

## Результат и ошибки

Возвращает `undefined` после записи запроса. Повтор безопасен, а завершённая задача сохраняет результат. Поток, заметивший отмену, завершится с ошибкой. Для поддерживаемых парных запросов среда пытается отправить Styx flush и закрыть fid. Провайдер мог уже выполнить часть операции.

## Доступность

Расширение FlashVM для AS1/AS2. Парный плеер подключает `Async`. При встраивании хост вызывает `fvm_async_install` и обслуживает очередь таймеров владельца.

## Пример

Владелец получит итоговый статус при завершении задачи. Если задача успела выполниться до отмены, результат будет успешным.

```actionscript
var task = asinc {
    var pause = thread.sleepMs(1000);
    return 42;
};
task.cancel();
task.onDone(function(result) {
    trace(result.status);
});
```

[AsyncTask.poll](AsyncTask.poll.md) · [Async.cancel](Async.cancel.md) · [Руководство по реализации](../../../flashVM/doc/ASINC_CANCEL.ru.md) · [Реализация](../../../flashVM/src/standard/async_tasks.cpp)
