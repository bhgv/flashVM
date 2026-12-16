// Copyright (c) 2026 bhgv
// EN: Start a task in the deepest loaded domain and park it on a live channel.
// RU: Запустить задачу в самом глубоком загруженном домене и ждать в живом канале.
package demo
{
    import flash.display.MovieClip;
    import flashvm.Async;
    import flashvm.Channel;
    import flashvm.Ref;
    import flashvm.Task;
    import flashvm.TaskResult;

    public class WorkerLifetimeLeaf extends MovieClip
    {
        // EN: Start a task using gate and publish its launch through ready.
        // RU: Запустить задачу с gate и сообщить о запуске через ready.
        public function launch(ready:Ref, gate:Channel):Task
        {
            var task:Task = Async.run(wait, ready, gate);
            task.onDone(completed);
            return task;
        }

        // EN: Signal that the worker has entered its engine, then wait on gate.
        // RU: Подтвердить вход в движок потока и ждать в gate.
        private static function wait(ready:Ref, gate:Channel):*
        {
            trace("worker copy");
            ready.value = true;
            return gate.recv();
        }

        // EN: Report an unexpected delivery to this task's unloaded domain.
        // RU: Сообщить о неожиданной доставке в выгруженный домен задачи.
        private function completed(result:TaskResult):void
        {
            trace("unexpected leaf completion", result.status);
        }
    }
}
