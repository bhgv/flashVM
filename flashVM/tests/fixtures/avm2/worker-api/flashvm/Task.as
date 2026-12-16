// Copyright (c) 2026 bhgv
// EN: Declare the native completion method without emitting an implementation.
// RU: Объявить нативный метод завершения без включения реализации.
package flashvm
{
    public final class Task
    {
        public function onDone(callback:Function):void {}

        // EN: Declare the player-provided status snapshot. / RU: Объявить снимок состояния от плеера.
        public function poll():TaskResult
        {
            return null;
        }
    }
}
