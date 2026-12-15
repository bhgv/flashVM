// Copyright (c) 2026 bhgv
// EN: Declare the owner callback for a worker completion.
// RU: Объявить обработчик завершения потока в контексте владельца.
package flashvm
{
    public final class Task
    {
        // EN: Request cancellation without blocking. RU: Запросить отмену без ожидания.
        public native function cancel():void;

        // EN: Read the current completion snapshot. RU: Прочитать снимок состояния задачи.
        public native function poll():TaskResult;

        // EN: Schedule callback on the launching context after this task completes.
        // RU: Запланировать callback в контексте запуска после завершения задачи.
        public native function onDone(callback:Function):void;
    }
}
