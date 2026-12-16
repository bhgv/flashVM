// Copyright (c) 2026 bhgv
// EN: Carry a live cell through a timer, a static worker and an owner callback.
// RU: Передать живую ячейку через таймер, статический метод потока и обработчик владельца.
package bridge
{
    import flash.display.MovieClip;
    import flash.geom.ColorTransform;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.setTimeout;
    import flashvm.Async;
    import flashvm.Channel;
    import flashvm.Ref;
    import flashvm.Table;
    import flashvm.Task;
    import flashvm.TaskResult;

    public class StaticCellMovie extends MovieClip
    {
        private static var local:Ref;  // Independently writable cell that stays in FlashVM.
        private static var other:Ref;  // Second imported lease, separate from the package alias.
        private static var tail:Ref;   // Another local cell passed near the end of the argument list.
        private static var waiting:Task; // Worker blocked on a separate channel enrollment.
        private static var ready:Ref;    // Live signal after the peer receives the request.
        private static var ownerColor:ColorTransform; // Ordinary owner-local color state.
        private static var restoring:Task; // Owner-side task observed during lazy class initialization.
        private static var classCell:FixedCellOwner; // Owner of the local cell tested during the paired session.

        // EN: Publish a local cell, then pass the imported lease to the owner callback.
        // RU: Опубликовать локальную ячейку и передать импортированную аренду вызову владельца.
        public function StaticCellMovie()
        {
            var open:Function = Channel.open;
            var wire:Channel = open("/avm2-cells");
            if (!("open" in Channel) || !("send" in wire) || !("recv" in wire) || !("token" in wire) ||
                "unknownMethod" in wire || getQualifiedClassName(wire) !== "flashvm::Channel" ||
                getQualifiedClassName(Channel) !== "flashvm::Channel" ||
                getDefinitionByName("flashvm::Ref") !== Ref || getQualifiedClassName(Async) !== "flashvm::Async")
            {
                throw "Channel membership does not expose its available methods";
            }
            StaticCellRelay.wire = wire;
            StaticCellRelay.localDisplay = this;
            checkTypedSlot(wire);
            AuthoredCellExchange.check(wire);
            checkStaticSlot(wire);
            var ownState:FixedCellOwner = new FixedCellOwner();
            ownState.amount = 4;
            var own:Ref = new Ref(ownState, "amount");
            var change:ICellChange = new CellChange();
            var send:Function = wire.send;
            send(own);
            wire.recv();
            if (ownState.amount !== 41 || !("amount" in ownState))
            {
                throw "DisVM did not update the declared wildcard field";
            }
            var updated:Ref = change.increase(own, 1);
            if (ownState.amount !== 42)
            {
                throw "The exported slot did not retain the cell identity";
            }
            wire.send(updated);
            setTimeout(queueReply, 1, wire.recv() as Ref);
        }


        // EN: Publish a uint field with its coercion and check remote writes through the original slot.
        // RU: Опубликовать поле uint с его преобразованием и проверить записи через исходный слот.
        private static function checkTypedSlot(wire:Channel):void
        {
            var typed:Ref = new Ref(StaticCellRelay, "typedShared");
            typed.value = "4294967298";
            wire.send("typed-avm2-cell");
            wire.send(typed);
            if (wire.recv() !== true || typed.value !== 4294967295 || StaticCellRelay.typedShared !== 4294967295)
            {
                throw "Limbo did not update the declared uint field";
            }
            typed.value = "-2";
            wire.send(typed);
            if (wire.recv() !== true || StaticCellRelay.typedShared !== 4294967294)
            {
                throw "originating uint conversion did not write the published cell";
            }
            trace("PASS AVM2 typed Styx slot lease");
        }


        // EN: Lease one public class slot to Limbo and read the write through both aliases.
        // RU: Передать публичный слот класса в Limbo и прочитать запись через обе ссылки.
        private static function checkStaticSlot(wire:Channel):void
        {
            var shared:Ref = new Ref(StaticCellRelay, "shared");
            var alias:Ref = new Ref(StaticCellRelay, "shared");
            if (alias.value !== undefined)
            {
                throw "uninitialized wildcard slot did not hold undefined";
            }
            StaticCellRelay.shared = 6;
            wire.send("static-avm2-cell");
            wire.send(shared);
            if (wire.recv() !== true || alias.value !== 31 || StaticCellRelay.shared !== 31)
            {
                throw "DisVM did not update the original class slot";
            }
            trace("PASS AVM2 public static slot lease");
        }


        // EN: Launch with two remote leases, two local cells and ordinary graph data.
        // RU: Запустить поток с двумя удалёнными арендами, двумя локальными ячейками и обычным графом.
        private static function queueReply(lease:Ref):void
        {
            StaticCellRelay.retain(lease);
            StaticCellRelay.wire.send("second-worker-cell");
            other = StaticCellRelay.wire.recv() as Ref;
            local = new Ref(9);
            StaticCellRelay.shared = 40;
            tail = new Ref(StaticCellRelay, "shared");
            var packet:Array = [{alias: lease, label: "ordinary"}, [other, local], 3, true];
            var table:Table = new Table();
            table[2] = 16;
            table[10] = 31;
            table[23] = 100;
            table["23"] = "named";
            table["tag"] = "leased";
            packet[0].table = table;
            packet[0].cycle = packet;
            var list:WorkerArray = new WorkerArray();
            list.ownerGraph = packet;
            list[1] = list;
            list["alias"] = packet[0];
            packet[0].authored = list;
            var record:WorkerRecord = new WorkerRecord(11);
            record.ownerGraph = packet;
            record.boundUpdate = record.addFromWorker;
            packet[0].record = record;
            packet[0].recordAlias = record;
            packet[0].update = record.boundUpdate;
            packet[0].constructionCount = WorkerRecord.constructionCount;
            packet[0].classes = [WorkerArray, ColorTransform, WorkerArray];
            ownerColor = new ColorTransform(2, 1, 1, 1, 9);
            packet[0].color = ownerColor;
            StaticCellRelay.retainPacket(packet, [other, local, tail, lease, "private", false]);
            StaticCellRelay.delta = 50;
            var run:Function = Async.run;
            if (!("run" in Async) || !("iterator" in table))
            {
                throw "Async or Table method is invisible to in";
            }
            var task:Task = run(StaticCellRelay.updateCell, lease, other, packet,
                7, "word", true, null, lease, local, 0, 27, false, tail, WorkerArray, ownerColor);
            restoring = task;
            packet[2] = 100;
            StaticCellRelay.delta = 80;
            if (!("onDone" in task) || getQualifiedClassName(task) !== "flashvm::Task")
            {
                throw "Task.onDone is invisible to in";
            }
            var done:Function = task.onDone;
            done(workerFinished);
        }


        // EN: A lazy initializer can poll this result before the result is published.
        // RU: Ленивый инициализатор может опросить задачу до публикации результата.
        public static function pendingDuringRestore():Boolean
        {
            if (restoring == null)
            {
                return false;
            }
            var state:TaskResult = restoring.poll();
            return !state.done && state.value === undefined;
        }


        // EN: Verify the detached result and the unchanged owner-local scalar before replying.
        // RU: Сверить результат потока и локальное число владельца перед ответом.
        private static function workerFinished(result:TaskResult):void
        {
            if (!result.done || result.status !== 0 || !("done" in result) || !("status" in result) ||
                !("value" in result) || getQualifiedClassName(result) !== "flashvm::TaskResult" || StaticCellRelay.delta !== 80 ||
                StaticCellRelay.pending.value !== 57 || other.value !== 14 || local.value !== 12 ||
                tail.value !== 43 || StaticCellRelay.shared !== 43)
            {
                throw "static worker snapshot mismatch";
            }
            var packet:Array = result.value as Array;
            var table:Table = packet[0].table as Table;
            var color:ColorTransform = packet[0].color as ColorTransform;
            if (packet[0].alias !== packet[4] || packet[0].cycle !== packet ||
                packet[0].label !== "ordinary" || packet[0].workerOnly !== true ||
                "workerOnly" in StaticCellRelay.snapshot[0] || StaticCellRelay.snapshot[2] !== 100 ||
                packet[2] !== 3 || packet[3] !== true ||
                packet[1][0].value !== 14 || packet[1][1].value !== 12 || packet[4].value !== 57 ||
                packet[5].value !== 43 || table == null || table[2] !== 17 || table[19] !== 99 ||
                table["tag"] !== "leased" || 23 in table || "23" in table ||
                color !== packet[6] || color === ownerColor || color.redMultiplier !== 2 ||
                color.redOffset !== 12 || ownerColor.redOffset !== 9)
            {
                throw "returned graph lost data, leases or identity";
            }
            var list:WorkerArray = StaticCellRelay.snapshot[0].authored as WorkerArray;
            if (list.label !== "initial" || list.length !== 2 || list[1] !== list)
            {
                throw "worker changed the owner Array subclass";
            }
            var returned:WorkerArray = packet[0].authored as WorkerArray;
            if (returned == null || returned === list || returned.ownerGraph !== packet ||
                returned[1] !== returned || returned["alias"] !== packet[0] ||
                returned.label !== "worker" || returned.length !== 3 || returned[2] !== 3)
            {
                throw "returned Array lost its class, fields or aliases";
            }
            var classes:Array = packet[0].classes;
            if (classes[0] !== WorkerArray || classes[1] !== ColorTransform || classes[0] !== classes[2] ||
                classes[3] !== Ref || StaticCellRelay.snapshot[0].classes.length !== 3)
            {
                throw "returned graph lost the identity of a class or mutated the owner graph";
            }
            var fresh:LazyWorkerArray = packet[7] as LazyWorkerArray;
            if (fresh == null || fresh[0] !== packet || fresh[1] !== fresh ||
                fresh.label() !== "worker-only construction" || LazyWorkerArray.constructorRuns !== 0 ||
                !LazyWorkerArray.observedPending)
            {
                throw "lazy owner class lost its identity, state or pending result";
            }
            restoring = null;
            var sourceRecord:WorkerRecord = StaticCellRelay.snapshot[0].record as WorkerRecord;
            var resultRecord:WorkerRecord = packet[0].record as WorkerRecord;
            if (sourceRecord.current() !== 11 || resultRecord == null || resultRecord === sourceRecord ||
                resultRecord !== packet[0].recordAlias || resultRecord.ownerGraph !== packet ||
                resultRecord.current() !== 14 || WorkerRecord.constructorRuns !== 1)
            {
                throw "returned Object subclass lost its class, fields or aliases";
            }
            var update:Function = packet[0].update as Function;
            var count:Function = packet[0].constructionCount as Function;
            if (update == null || update !== resultRecord.boundUpdate || update === sourceRecord.boundUpdate ||
                count == null || count() !== 1 || update(resultRecord, 2) !== resultRecord ||
                resultRecord.current() !== 16 || sourceRecord.current() !== 11)
            {
                throw "returned method did not bind to the restored receiver";
            }
            trace("PASS AVM2 bound method graph");
            trace("PASS AVM2 authored Object snapshot");
            trace("PASS AVM2 authored Array snapshot");
            trace("PASS AVM2 table iterator");
            packet[1][1].value = 13;
            packet[5].value = 44;
            if (local.value !== 13 || tail.value !== 44)
            {
                throw "returned local lease no longer points at the original cell";
            }
            Async.run(sourceRecord.addFromWorker, sourceRecord, 8).onDone(boundObjectChecked);
        }


        // EN: Verify the bound Object receiver snapshot, then try the Array receiver profile.
        // RU: Сверить снимок связанного Object, затем проверить получателя Array.
        private static function boundObjectChecked(result:TaskResult):void
        {
            var source:WorkerRecord = StaticCellRelay.snapshot[0].record as WorkerRecord;
            var copy:WorkerRecord = result.value as WorkerRecord;
            if (!result.done || result.status !== 0 || copy == null || copy === source ||
                copy.ownerGraph[0].record !== copy || copy.current() !== 19 ||
                source.current() !== 11 || WorkerRecord.constructorRuns !== 1)
            {
                throw "bound Object method did not return an independent receiver";
            }
            var list:WorkerArray = StaticCellRelay.snapshot[0].authored as WorkerArray;
            Async.run(list.pushFromWorker, list, 27).onDone(boundArrayChecked);
        }


        // EN: Verify the bound Array receiver snapshot and continue the live cell exchange.
        // RU: Сверить снимок связанного Array и продолжить обмен живыми ячейками.
        private static function boundArrayChecked(result:TaskResult):void
        {
            var source:WorkerArray = StaticCellRelay.snapshot[0].authored as WorkerArray;
            var copy:WorkerArray = result.value as WorkerArray;
            if (!result.done || result.status !== 0 || copy == null || copy === source ||
                copy[1] !== copy || copy.length !== 3 || copy[2] !== 27 || source.length !== 2)
            {
                throw "bound Array method did not return an independent receiver";
            }
            trace("PASS AVM2 bound instance workers");
            restoring = Async.run(StaticCellRelay.returnClass, false);
            restoring.onDone(authoredClassReturned);
        }


        // EN: Resolve the returned token before publishing the TaskResult.
        // RU: Разрешить возвращённый токен до публикации TaskResult.
        private static function authoredClassReturned(result:TaskResult):void
        {
            if (!result.done || result.status !== 0 || result.value !== WorkerResultType ||
                !WorkerResultType.observedPending)
            {
                throw "returned class lost its owner identity or initialization order";
            }
            restoring = null;
            Async.run(StaticCellRelay.returnClass, true).onDone(builtinClassReturned);
        }


        // EN: The built-in token also resolves to the same owner-side Class.
        // RU: Нативный токен тоже разрешается в тот же Class владельца.
        private static function builtinClassReturned(result:TaskResult):void
        {
            if (!result.done || result.status !== 0 || result.value !== Array)
            {
                throw "returned native Class has the wrong identity";
            }
            trace("PASS AVM2 Class task result");
            restoring = Async.run(StaticCellRelay.returnClassGraph);
            restoring.onDone(classGraphReturned);
        }


        // EN: Check a lazy class repeated in a cyclic result and initialized by the owner.
        // RU: Проверить ленивый класс в нескольких местах циклического результата владельца.
        private static function classGraphReturned(result:TaskResult):void
        {
            var graph:Array = result.value as Array;
            if (!result.done || result.status !== 0 || graph == null || graph[0] !== graph[2].klass ||
                graph[0] !== WorkerGraphResultType || graph[1] !== Boolean || graph[2].cycle !== graph ||
                !WorkerGraphResultType.observedPending)
            {
                throw "a cyclic result lost its lazy class or nested aliases";
            }
            restoring = null;
            trace("PASS AVM2 Class graph identity");
            checkCapturedClass(result);
        }


        // EN: Test the Class aliases alongside an activation field owned by this heap.
        // RU: Проверить ссылки Class рядом с полем активации, принадлежащим этой куче.
        private static function checkCapturedClass(ownerOnly:*):void
        {
            var captured:Class = WorkerArray;
            var nested:Array = [captured];
            var probe:Function = function(supplied:Class, operation:int):*
            {
                if (operation === 1)
                {
                    return ownerOnly;
                }
                if (operation === 2)
                {
                    ownerOnly = 37;
                    return ownerOnly === 37;
                }
                return supplied === captured && nested[0] === supplied && supplied === WorkerArray;
            };
            captureProbe = probe;
            Async.run(probe, captured, 0).onDone(captureClassChecked);
        }


        private static var captureProbe:Function; // Shared owner closure for the three operations. / Замыкание для трёх операций.


        // EN: Check aliases, then attempt to read only the isolated field in a separate worker.
        // RU: Проверить ссылки, затем прочитать изолированное поле в отдельном потоке.
        private static function captureClassChecked(result:TaskResult):void
        {
            if (!result.done || result.status !== 0 || result.value !== true)
            {
                throw "a captured class diverged from the worker argument";
            }
            trace("PASS AVM2 Class capture aliases");
            Async.run(StaticCellMovie.captureProbe, WorkerArray, 1).onDone(captureReadChecked);
        }


        // EN: Verify the read error before replacing the slot in a new worker's copy.
        // RU: Проверить ошибку чтения перед записью в копию слота в новом потоке.
        private static function captureReadChecked(result:TaskResult):void
        {
            if (!result.done || result.status !== -4)
            {
                trace("capture read", result.done, result.status, result.value);
                throw "an owner-only capture was readable in the worker";
            }
            Async.run(StaticCellMovie.captureProbe, WorkerArray, 2).onDone(captureWriteChecked);
        }


        // EN: Compare the worker's replacement and the original owner-side object.
        // RU: Сверить замену в потоке и исходный объект у владельца.
        private static function captureWriteChecked(result:TaskResult):void
        {
            if (!result.done || result.status !== 0 || result.value !== true)
            {
                trace("capture write", result.done, result.status, result.value);
                throw "an isolated capture could not be rebound";
            }
            var original:Function = StaticCellMovie.captureProbe;
            var value:* = original(WorkerArray, 1);
            if (getQualifiedClassName(value) !== "flashvm::TaskResult")
            {
                throw "rebinding an isolated capture changed the owner slot";
            }
            trace("PASS AVM2 owner-only capture isolation");
            captureProbe = null;
            Async.run(StaticCellRelay.readOwnerDisplay).onDone(isolationChecked);
        }


        // EN: Require display isolation and worker-local changes to both class aliases.
        // RU: Проверить изоляцию сцены и локальные для потока изменения обеих ссылок на классы.
        private static function isolationChecked(result:TaskResult):void
        {
            const Unsupported:int = -4;
            if (!result.done || result.status !== Unsupported || !(StaticCellRelay.localDisplay is MovieClip) ||
                StaticCellRelay.colorClass !== ColorTransform || bridgeClass !== Ref)
            {
                throw "worker changed an owner alias or read an isolated display object";
            }
            trace("PASS AVM2 built-in classes and owner isolation");
            classCell = new FixedCellOwner();
            classCell.linked = new FixedCellOwner();
            classCell.linked.amount = 7;
            Async.run(FixedCellOwner.changeLink, new Ref(classCell, "linked")).onDone(classCellChecked);
        }


        // EN: Read both aliases before resuming the paired cancellation test.
        // RU: Прочитать обе ссылки перед продолжением проверки отмены парного запроса.
        private static function classCellChecked(result:TaskResult):void
        {
            var link:Ref = result.value as Ref;
            if (result.status !== 0 || !link || !(link.value is FixedCellOwner) || classCell.linked.amount !== 13)
            {
                throw "paired AVM2 worker lost its local class cell";
            }
            trace("PASS AVM2 local class cell in a Styx session");
            classCell = null;
            ready = new Ref(false);
            waiting = Async.run(StaticCellRelay.awaitPacket, ready);
            waiting.onDone(workerCancelled);
            setTimeout(cancelWait, 20);
        }


        // EN: Cancel only after the worker has reached the paired request.
        // RU: Отменить только после того, как поток дошёл до парного запроса.
        private static function cancelWait():void
        {
            if (ready.value)
            {
                waiting.cancel();
            }
            else
            {
                setTimeout(cancelWait, 20);
            }
        }


        // EN: Check that the owner's enrollment still carries the next peer message.
        // RU: Проверить, что канал владельца доставляет следующее сообщение партнёра.
        private static function workerCancelled(result:TaskResult):void
        {
            if (!result.done || (result.status !== -1 && result.status !== -6))
            {
                throw "remote receive did not cancel";
            }
            StaticCellRelay.wire.send("worker-cancelled");
            if (StaticCellRelay.wire.recv() !== true)
            {
                throw "owner lost the next message after worker cancellation";
            }
            trace("PASS AVM2 paired receive cancelled");
            // EN: Re-enroll before sending both original leases back through the same endpoint.
            // RU: Подключиться заново перед возвратом обеих исходных ссылок через тот же узел.
            StaticCellRelay.wire["delete"]();
            var open:Function = Channel.open;
            StaticCellRelay.wire = open("/avm2-cells");
            StaticCellRelay.wire.send(other);
            trace("PASS AVM2 channel reopened");
            Async.post(StaticCellRelay.sendBack);
        }
    }
}
