// Copyright (c) 2026 bhgv
// EN: Declare the native completion record received from Task.onDone.
// RU: Объявить нативную запись завершения из Task.onDone.
package flashvm
{
    public final class TaskResult
    {
        // EN: Read whether the worker has finished. RU: Прочитать признак завершения потока.
        public native function get done():Boolean;

        // EN: Read the worker's native result code. RU: Прочитать нативный код результата потока.
        public native function get status():int;

        // EN: Read the returned value. RU: Прочитать возвращённое значение.
        public native function get value():*;
    }
}
