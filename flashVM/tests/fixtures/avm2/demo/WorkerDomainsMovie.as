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
    import flashvm.Channel;
    import flashvm.Ref;
    import flashvm.Task;
    import flashvm.TaskResult;

    public class WorkerDomainsMovie extends MovieClip
    {
        private var baseMovie:Loader;
        private var derivedMovie:Loader;
        private var isolatedMovie:Loader;
        private var baseDomain:ApplicationDomain;
        private var derivedDomain:ApplicationDomain;
        private var isolatedDomain:ApplicationDomain;
        private var baseType:Class;
        private var derivedType:Class;
        private var isolatedType:Class;
        private var originalBase:*;
        private var originalDerived:*;
        private var originalIsolated:*;
        private var classLink:Ref;
        private var classChannel:Channel;
        private var job:Task;

        // EN: Load the base and prepare a child scope for the separate derived SWF.
        // RU: Загрузить базу и подготовить дочернюю область для отдельного SWF подкласса.
        public function WorkerDomainsMovie()
        {
            stop();
            baseDomain = new ApplicationDomain(ApplicationDomain.currentDomain);
            derivedDomain = new ApplicationDomain(baseDomain);
            isolatedDomain = new ApplicationDomain();
            baseMovie = new Loader();
            derivedMovie = new Loader();
            isolatedMovie = new Loader();
            baseMovie.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            derivedMovie.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            isolatedMovie.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            baseMovie.contentLoaderInfo.addEventListener(Event.COMPLETE, loadDerived);
            derivedMovie.contentLoaderInfo.addEventListener(Event.COMPLETE, loadIsolated);
            isolatedMovie.contentLoaderInfo.addEventListener(Event.COMPLETE, launch);
            baseMovie.load(new URLRequest("worker-base.swf"), new LoaderContext(false, baseDomain));
        }

        // EN: Load the same class name into an independent application domain.
        // RU: Загрузить класс с тем же именем в независимый домен приложений.
        private function loadIsolated(event:Event):void
        {
            isolatedMovie.load(new URLRequest("worker-base.swf"), new LoaderContext(false, isolatedDomain));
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
            isolatedType = isolatedDomain.getDefinition("demo.CrossWorkerBase") as Class;
            originalBase = new baseType(7);
            originalDerived = new derivedType(20);
            originalIsolated = new isolatedType(100);
            var inherited:Function = originalDerived.adjust;
            var graph:Array = [originalBase, originalDerived, originalBase, inherited, inherited, derivedType, baseType];
            graph.push(graph);
            graph.push([originalIsolated, originalIsolated.adjust, isolatedType, originalIsolated]);
            graph.push("measure");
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
            var unrelated:Array = graph[8] as Array;
            trace("unrelated", value[5], value[6], unrelated[2] === isolatedType, unrelated[0] === unrelated[3],
                unrelated[0] is isolatedType, unrelated[0] is baseType, unrelated[0].total, originalIsolated.total);
            trace("protected names", value[7], value[8]);
            checkClassIdentity();
        }

        // EN: Reject the same qualified type name from an unrelated application domain.
        // RU: Отклонить одноимённый тип из независимого домена приложений.
        private function checkClassIdentity():void
        {
            var link:Ref = new Ref(originalDerived, "externalLink");
            link.value = originalBase;
            try
            {
                link.value = originalIsolated;
                trace("same-name class accepted");
            }
            catch (error:*)
            {
                trace("same-name class rejected", link.value === originalBase, originalDerived.externalLink === originalBase);
            }
            classLink = link;
            classChannel = new Channel("local", 1);
            job = Async.run(rewriteClassLink, [link, link, baseType, derivedType, originalIsolated], classChannel);
            job.onDone(completeClassLink);
        }


        // EN: Validate a replacement in the worker and return the shared lease by two routes.
        // RU: Проверить замену в потоке и вернуть общую аренду двумя способами.
        private static function rewriteClassLink(input:Array, channel:Channel):Array
        {
            var cell:Ref = input[0];
            var base:Class = input[2];
            var derived:Class = input[3];
            var prior:* = cell.value;
            var rejected:Boolean = false;
            try
            {
                cell.value = input[4];
            }
            catch (error:TypeError)
            {
                rejected = error.errorID === 1034 && cell.value.total === prior.total;
            }
            cell.value = new derived(41);
            channel.send(cell);
            return [cell, input[0] === input[1], prior is base, prior.total, rejected];
        }


        // EN: Observe a worker replacement and write back through the queue and returned Ref.
        // RU: Прочитать замену из потока и записать через очередь и возвращённую ссылку.
        private function completeClassLink(result:TaskResult):void
        {
            trace("class lease status", result.status);
            if (result.status != 0)
            {
                return;
            }
            var returned:Array = result.value as Array;
            var fromChannel:Ref = classChannel.recv() as Ref;
            trace("worker class lease", returned[1], returned[2], returned[3], returned[4],
                originalDerived.externalLink is derivedType, fromChannel.value.total);
            fromChannel.value = null;
            trace("class lease null", classLink.value === null, originalDerived.externalLink === null,
                returned[0].value === null);
            originalDerived.externalLink = originalBase;
            trace("owner class lease", returned[0].value is baseType, returned[0].value.total, baseType.constructed);
        }

        // EN: Report a rejected fixture load before any task starts.
        // RU: Сообщить об отклонённой загрузке до запуска задачи.
        private function failed(event:IOErrorEvent):void
        {
            trace("worker fixture load failed", event.text);
        }
    }
}
