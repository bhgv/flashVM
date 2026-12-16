// Copyright (c) 2026 bhgv
// EN: Transfer a graph across the application domains used by a loaded subclass.
// RU: Передать граф между доменами приложений загруженного подкласса.
package demo
{
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.net.URLRequest;
    import flash.system.ApplicationDomain;
    import flash.system.LoaderContext;
    import flashvm.Async;
    import flashvm.Task;
    import flashvm.TaskResult;

    public class WorkerDomainsMovie extends MovieClip
    {
        private var baseMovie:Loader;
        private var derivedMovie:Loader;
        private var baseDomain:ApplicationDomain;
        private var derivedDomain:ApplicationDomain;
        private var baseType:Class;
        private var derivedType:Class;
        private var originalBase:*;
        private var originalDerived:*;
        private var job:Task;

        // EN: Load the base and prepare a child scope for the separate derived SWF.
        // RU: Загрузить базу и подготовить дочернюю область для отдельного SWF подкласса.
        public function WorkerDomainsMovie()
        {
            stop();
            baseDomain = new ApplicationDomain(ApplicationDomain.currentDomain);
            derivedDomain = new ApplicationDomain(baseDomain);
            baseMovie = new Loader();
            derivedMovie = new Loader();
            baseMovie.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            derivedMovie.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            baseMovie.contentLoaderInfo.addEventListener(Event.COMPLETE, loadDerived);
            derivedMovie.contentLoaderInfo.addEventListener(Event.COMPLETE, launch);
            baseMovie.load(new URLRequest("worker-base.swf"), new LoaderContext(false, baseDomain));
        }

        // EN: Load the subclass after its parent definition becomes visible.
        // RU: Загрузить подкласс после публикации определения базы.
        private function loadDerived(event:Event):void
        {
            derivedMovie.load(new URLRequest("worker-derived.swf"), new LoaderContext(false, derivedDomain));
        }

        // EN: Launch a bound method from the derived plan with aliases across the shared graph.
        // RU: Запустить связанный метод производного плана с общими ссылками в графе.
        private function launch(event:Event):void
        {
            baseType = baseDomain.getDefinition("demo.CrossWorkerBase") as Class;
            derivedType = derivedDomain.getDefinition("demo.CrossWorkerDerived") as Class;
            originalBase = new baseType(7);
            originalDerived = new derivedType(20);
            var inherited:Function = originalDerived.adjust;
            var graph:Array = [originalBase, originalDerived, originalBase, inherited, inherited, derivedType, baseType];
            graph.push(graph);
            trace("owner ready", originalBase.total, originalDerived.total, originalDerived.localValue);
            job = Async.run(originalDerived.copyGraph, graph);
            job.onDone(complete);
        }

        // EN: Check both exact class tokens, restored bound receiver and independent field tables.
        // RU: Проверить оба точных класса, связанного получателя и независимые таблицы полей.
        private function complete(result:TaskResult):void
        {
            trace("worker status", result.done, result.status);
            if (result.status != 0)
            {
                return;
            }
            var value:Array = result.value as Array;
            var graph:Array = value[0] as Array;
            trace("worker graph", value[1], value[2], value[3], value[4],
                graph[0] === graph[2], graph[3] === graph[4], graph[7] === graph,
                graph[5] === derivedType, graph[6] === baseType,
                graph[0] is baseType, graph[1] is derivedType, graph[1] is baseType);
            trace("copied fields", graph[0].total, graph[1].total, graph[1].localValue,
                graph[3](2), graph[1].total);
            trace("owner fields", originalBase.total, originalDerived.total,
                originalDerived.localValue, baseType.constructed);
        }

        // EN: Report a rejected fixture load before any task starts.
        // RU: Сообщить об отклонённой загрузке до запуска задачи.
        private function failed(event:IOErrorEvent):void
        {
            trace("worker fixture load failed");
        }
    }
}
