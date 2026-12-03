# task.onDone(callback)

[English](ASINC_ON_DONE.md) · [Руководство по задачам](ASINC_TASK.ru.md) · [Реализация](../src/standard/async_tasks.cpp)

Установите функцию на задаче, возвращённой `asinc` или `Async.run`. До
постановки уведомления в очередь удерживайте объект задачи. Новая подписка
заменяет ожидающую. Аргумент `null` снимает её до постановки в очередь.
Метод возвращает `undefined`. Пропущенный аргумент или значение другого
типа приводит к ошибке аргумента.

Владелец ставит один вызов в очередь после приёма публикаций захватов
завершившейся задачи. Функция получает снимок `{done, status, value}` в
формате [`task.poll()`](ASINC_POLL.ru.md), где `done` равно true.
Ошибочная или отменённая задача передаёт свой код ошибки. Подписка на
уже завершённую задачу тоже ставится в очередь. Функция выполняется в
контексте запуска при обычной [обработке таймеров](ASYNC.md) и может
подписаться снова.

В парном плеере поток будит владельца при новой публикации захвата или
завершении. Встраивающая программа вызывает
[`fvm_timers_poll`](../include/flashvm/timers.h#L22) в контексте-владельце.

```actionscript
var task = asinc { return 42; };
task.onDone(function(result) {
    if (!result.status) {
        trace(result.value);
    }
});
```

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
<!-- source-links:end -->
