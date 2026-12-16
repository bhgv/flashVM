// Copyright (c) 2026 bhgv
// EN: Return an AS3 class, instance and bound method loaded in a worker's application.
// RU: Вернуть класс AS3, экземпляр и связанный метод из приложения рабочего потока.
package demo
{
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.system.ApplicationDomain;
    import flash.system.LoaderContext;
    import flash.utils.ByteArray;
    import flashvm.Async;
    import flashvm.Ref;
    import flashvm.Task;
    import flashvm.TaskResult;


    public class WorkerReturnedPlansMovie extends MovieClip
    {
        private var task:Task;          // Keep the worker alive through delivery. / Удерживать задачу до доставки.
        private var returnedType:Class; // Exact imported class token. / Точный импортированный класс.
        private var live:Ref;           // Retain the original writable cell. / Удерживать исходную ячейку.
        private var ownerSlot:WorkerCellOwner; // Own both backing cells. / Владеть обеими ячейками.


        // EN: Decode the fixture, seed the original plan, and launch the worker.
        // RU: Декодировать фильм, подготовить исходный план и запустить поток.
        public function WorkerReturnedPlansMovie()
        {
            stop();
            var guarded:Ref = checkUnportableSlot();
            CrossWorkerBase.constructed = 20;
            var hex:String = WorkerReturnBytes.image;
            var bytes:ByteArray = new ByteArray();
            var i:int = 0;
            for (; i + 8 <= hex.length; i += 8)
            {
                bytes.writeUnsignedInt(uint("0x" + hex.substr(i, 8)));
            }
            for (; i < hex.length; i += 2)
            {
                bytes.writeByte(int("0x" + hex.substr(i, 2)));
            }
            trace("owner start", CrossWorkerBase.constructed);
            ownerSlot = new WorkerCellOwner();
            ownerSlot.amount = 19;
            live = new Ref(ownerSlot, "amount");
            var fixed:Ref = new Ref(ownerSlot, "shared");
            trace("fixed initial", fixed.value);
            ownerSlot.shared = 8;
            var typed:Ref = new Ref(ownerSlot, "typed");
            trace("typed default", typed.value);
            typed.value = "4294967298";
            trace("typed local", ownerSlot.typed, typed.value is uint);
            task = Async.run(relayFromWorker, bytes, live, fixed, typed, guarded);
            task.onDone(received);
        }


        // EN: Verify catchable rejection before a class reference exports an unsupported live handle.
        // RU: Проверить перехват ошибки до передачи классовой ссылкой непереносимого ресурса.
        private function checkUnportableSlot():Ref
        {
            var owner:CrossWorkerBase = new CrossWorkerBase(99);
            owner.localLink = owner;
            owner.payload = new Loader();
            var guarded:Ref = new Ref(owner, "localLink");
            try
            {
                guarded.value = {};
                trace("wrong slot type accepted");
            }
            catch (error:TypeError)
            {
                trace("wrong slot type", error.errorID, guarded.value === owner);
            }
            try
            {
                Async.run(readGuarded, guarded);
                trace("unportable slot accepted");
            }
            catch (error:TypeError)
            {
                trace("unportable slot", error.errorID, guarded.value === owner);
            }
            owner.localLink = null;
            return guarded;
        }


        // EN: Read the guarded cell if a transfer could be launched.
        // RU: Прочитать защищённую ячейку, если запуск передачи возможен.
        private static function readGuarded(guarded:Ref):*
        {
            return guarded.value;
        }


        // EN: Return a graph restored from a nested task without loading a SWF in this task.
        // RU: Вернуть граф вложенной задачи без загрузки SWF в текущей задаче.
        private static function relayFromWorker(bytes:ByteArray, lease:Ref, fixed:Ref, typed:Ref, guarded:Ref):Array
        {
            var inner:Task = Async.run(loadInWorker, bytes, lease, fixed, typed, guarded);
            var reply:TaskResult = inner.poll();
            while (!reply.done)
            {
                reply = inner.poll();
            }
            if (reply.status != 0)
            {
                return null;
            }
            var graph:Array = reply.value as Array;
            var returned:Ref = graph[8] as Ref;
            returned.value = returned.value + 1;
            graph[10].value = "4294967299";
            return graph;
        }


        // EN: Fill the returned array from COMPLETE after the entry function returns it.
        // RU: Заполнить возвращаемый массив из COMPLETE после выхода из функции потока.
        private static function loadInWorker(bytes:ByteArray, lease:Ref, fixed:Ref, typed:Ref, guarded:Ref):Array
        {
            trace("worker copy");
            var graph:Array = [];
            var loader:Loader = new Loader();
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            loader.contentLoaderInfo.addEventListener(Event.COMPLETE, function(event:Event):void
            {
                var type:Class = domain.getDefinition("demo.CrossWorkerDerived") as Class;
                var instance:* = new type(7);
                var adjust:Function = instance.adjust;
                type.copiedState = 42;
                lease.value = lease.value + 3;
                fixed.value = fixed.value + 4;
                typed.value = -1;
                var rejected:Boolean = false;
                try
                {
                    guarded.value = instance;
                }
                catch (error:TypeError)
                {
                    rejected = error.errorID === 1034 && guarded.value === null;
                }
                graph.push(instance, instance, type, adjust, adjust, CrossWorkerBase,
                    CrossWorkerBase.constructed, graph, lease, lease, typed, typed.value, rejected, guarded);
            });
            loader.loadBytes(bytes, new LoaderContext(false, domain));
            return graph;
        }


        // EN: Verify exact old and new class identities, aliases, and changes isolated from the owner.
        // RU: Проверить точные классы, общие ссылки и изоляцию изменений от владельца.
        private function received(result:TaskResult):void
        {
            trace("load status", result.done, result.status);
            if (result.status != 0)
            {
                return;
            }
            var graph:Array = result.value as Array;
            returnedType = graph[2] as Class;
            trace("returned graph", graph[0] === graph[1], graph[3] === graph[4], graph[7] === graph,
                graph[0] is returnedType, graph[0] is CrossWorkerBase, graph[5] === CrossWorkerBase);
            trace("returned fields", graph[3](3), graph[0].total, graph[0].localValue, returnedType.copiedState);
            trace("owner scope", CrossWorkerBase.constructed, graph[6],
                ApplicationDomain.currentDomain.hasDefinition("demo.CrossWorkerDerived"));
            trace("fixed return", ownerSlot.shared);
            trace("typed remote", graph[11], graph[10].value, ownerSlot.typed);
            trace("late plan rejected", graph[12], graph[13].value === null);
            ownerSlot.typed = 9;
            trace("typed owner", graph[10].value);
            trace("returned lease", graph[8] === graph[9], live.value, ownerSlot.amount,
                "amount" in ownerSlot, ownerSlot.propertyIsEnumerable("amount"));
            graph[8].value = 29;
            trace("owner lease", live.value, ownerSlot.amount);
            ownerSlot.amount = 31;
            trace("owner write", graph[8].value);
            trace("slot deleted", delete ownerSlot.amount, "amount" in ownerSlot);
            ownerSlot.amount = 37;
            graph[8].value = 41;
            trace("slot recreated", ownerSlot.amount, graph[8].value);
            checkClassRefs(graph[0], returnedType);
            task = Async.run(copyAgain, graph);
            task.onDone(receivedAgain);
        }


        // EN: Use checked references from both sides of the foreign inheritance edge.
        // RU: Использовать проверяемые ссылки по обе стороны междоменного наследования.
        private function checkClassRefs(value:*, kind:Class):void
        {
            var inherited:Ref = new Ref(value, "localLink");
            var external:Ref = new Ref(value, "externalLink");
            var statics:Ref = new Ref(kind, "rootLink");
            trace("class ref defaults", inherited.value, external.value, statics.value);
            inherited.value = value;
            external.value = value;
            statics.value = value;
            trace("class ref identities", value.localLink === value, value.externalLink === value, kind.rootLink === value);
            try
            {
                external.value = {};
                trace("class ref invalid accepted");
            }
            catch (error:*)
            {
                trace("class ref rejected", external.value === value);
            }
            value.localLink = null;
            external.value = undefined;
            kind.rootLink = null;
            trace("class ref cleared", inherited.value, value.externalLink, statics.value);
        }


        // EN: Snapshot the returned class again with its original base and the private facade.
        // RU: Снова снять снимок возвращённого класса вместе с исходной базой и частной областью.
        private static function copyAgain(graph:Array):Array
        {
            trace("worker copy");
            return [graph[0] is graph[2], graph[0] is CrossWorkerBase, graph[3](1), graph[2].copiedState, graph[2]];
        }


        // EN: Compare the second returned token with the class introduced by the first result.
        // RU: Сверить второй возвращённый токен с классом из первого результата.
        private function receivedAgain(result:TaskResult):void
        {
            trace("copy status", result.done, result.status);
            if (result.status == 0)
            {
                var values:Array = result.value as Array;
                trace("copy again", values[0], values[1], values[2], values[3], values[4] === returnedType);
            }
        }
    }
}
