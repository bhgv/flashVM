// Copyright (c) 2026 bhgv
// EN: Check cancellation of a nested movie's waiting task on Loader unload.
// RU: Проверить отмену ожидающей задачи вложенного фильма при выгрузке Loader.
package demo
{
    import flash.display.DisplayObject;
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.net.URLRequest;
    import flashvm.Channel;
    import flashvm.Ref;
    import flashvm.Task;
    import flashvm.TaskResult;

    public class WorkerLifetimeMovie extends MovieClip
    {
        private var outer:Loader;          // EN: Unload boundary. / RU: Граница выгрузки.
        private var inner:Loader;          // EN: Loader in the retired scope. / RU: Загрузчик в выгружаемой области.
        private var leaf:DisplayObject;    // EN: Retained detached child. / RU: Удерживаемый отсоединённый потомок.
        private var task:Task;             // EN: Task retained through unload. / RU: Задача, удерживаемая при выгрузке.
        private var ready:Ref;             // EN: Worker entry signal. / RU: Сигнал входа в задачу.
        private var gate:Channel;           // EN: Open, empty worker queue. / RU: Открытая пустая очередь задачи.
        private var requested:Boolean;     // EN: Unload already submitted. / RU: Выгрузка уже запрошена.
        private var unloaded:Boolean;      // EN: Unload event observed. / RU: Получено событие выгрузки.
        private var detachedFrame:Boolean; // EN: Host listener observed detached leaf. / RU: Основной фильм получил событие отсоединённого потомка.
        private var checkedFrames:int;     // EN: Owner ticks after observing task stop. / RU: Такты владельца после остановки задачи.

        // EN: Mount the branch in the display tree and observe its lifetime.
        // RU: Присоединить ветвь к сцене и следить за её сроком жизни.
        public function WorkerLifetimeMovie()
        {
            outer = new Loader();
            addChild(outer);
            ready = new Ref(false);
            gate = new Channel("local", 1);
            outer.contentLoaderInfo.addEventListener(Event.COMPLETE, branchLoaded);
            outer.contentLoaderInfo.addEventListener(Event.UNLOAD, branchUnloaded);
            addEventListener(Event.ENTER_FRAME, tick);
            outer.load(new URLRequest("worker-base.swf"));
        }

        // EN: Subscribe to completion of the branch's nested request.
        // RU: Подписаться на завершение вложенного запроса ветви.
        private function branchLoaded(event:Event):void
        {
            inner = Object(outer.content).nested;
            inner.contentLoaderInfo.addEventListener(Event.COMPLETE, workerLoaded);
        }

        // EN: Launch the task from the nested movie's own application context.
        // RU: Запустить задачу из контекста приложения вложенного фильма.
        private function workerLoaded(event:Event):void
        {
            leaf = inner.content;
            task = Object(leaf).launch(ready, gate);
        }

        // EN: Unload only after the worker enters its native waiting path.
        // RU: Выгрузить фильм после входа рабочего потока в ожидание.
        private function tick(event:Event):void
        {
            if (!requested && task && ready.value)
            {
                requested = true;
                trace("retire requested", leaf.stage === stage);
                outer.unload();
                return;
            }
            if (!unloaded || !detachedFrame)
            {
                return;
            }
            var result:TaskResult = task.poll();
            if (result.done)
            {
                checkedFrames++;
                if (checkedFrames == 3)
                {
                    trace("retired worker", result.status == -1 || result.status == -6);
                    removeEventListener(Event.ENTER_FRAME, tick);
                }
            }
        }

        // EN: Observe that the whole branch detached and preserve a host listener.
        // RU: Проверить отсоединение ветви и сохранить слушателя основного фильма.
        private function branchUnloaded(event:Event):void
        {
            unloaded = true;
            trace("retire unloaded", outer.content === null, leaf.stage === null);
            leaf.addEventListener("exitFrame", formerFrame);
        }

        // EN: Confirm delivery to a retained leaf listener owned by the host movie.
        // RU: Подтвердить доставку удерживаемому потомку в слушатель основного фильма.
        private function formerFrame(event:Event):void
        {
            detachedFrame = true;
            trace("retire listener", event.target === leaf && leaf.stage === null);
            leaf.removeEventListener(event.type, formerFrame);
        }
    }
}
