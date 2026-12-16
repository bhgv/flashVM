// Copyright (c) 2026 bhgv
// EN: Keep the live channel and returned Ref in class slots across an owner callback.
// RU: Хранить живой канал и возвращаемый Ref в слотах класса между вызовами владельца.
package bridge
{
    import flashvm.Channel;
    import flashvm.Ref;
    import flashvm.Table;
    import flash.geom.ColorTransform;
    import flash.utils.getQualifiedClassName;

    public final class StaticCellRelay
    {
        public static var wire:Channel;              // Mounted StyxRPC channel.
        public static var pending:Ref;               // Limbo lease held until the callback.
        public static var snapshot:Array;           // Another entry point into the argument graph.
        public static var hidden:Array;             // Independent graph with implicit live references.
        public static var localDisplay:Object;      // Scene object available in the owner only.
        public static var delta:int = 2;            // Scalar copied at launch, then written in each VM.
        public static var shared:*;                 // Original class slot leased through Ref.
        public static var typedShared:uint;         // Declared numeric cell leased to Limbo.
        public static var colorClass:Class;         // Built-in class copied by its native identity.
        public static var retainedUpdate:Function; // Method alias copied from the packet.


        // EN: Keep one lease in both a package and a class slot.
        // RU: Сохранить одну аренду в слоте пакета и в поле класса.
        public static function retain(lease:Ref):void
        {
            bridgeLease = lease;
            pending = lease;
        }


        // EN: Keep graph aliases and an independent collection in implicit worker slots.
        // RU: Сохранить ссылки на граф и независимую коллекцию в неявных слотах потока.
        public static function retainPacket(packet:Array, model:Array):void
        {
            snapshot = packet;
            bridgeSnapshot = packet[0];
            hidden = model;
            retainedUpdate = packet[0].update;
            colorClass = ColorTransform;
            bridgeClass = Ref;
        }


        // EN: Follow a cyclic graph and update four separate cells through live references.
        // RU: Проверить циклический граф и изменить четыре отдельные ячейки через живые ссылки.
        public static function updateCell(argument:Ref, other:Ref, packet:Array, ...extras):Array
        {
            if (colorClass !== ColorTransform || bridgeClass !== Ref)
            {
                throw "worker lost the native class identities in its entered slots";
            }
            var sample:ColorTransform = new colorClass(2, 1, 1, 1, 9);
            var cell:Ref = new bridgeClass(123);
            if (sample.redOffset !== 9 || cell.value !== 123)
            {
                throw "worker class aliases could not construct native values";
            }
            colorClass = Boolean;
            bridgeClass = Number;
            if (pending !== argument || bridgeLease !== argument || packet[0].alias !== argument ||
                packet[0].cycle !== packet || packet[1][0] !== other || packet[0].label !== "ordinary" ||
                snapshot !== packet || bridgeSnapshot !== packet[0] || hidden[0] !== other ||
                hidden[1] !== packet[1][1] || hidden[2] !== extras[9] || hidden[3] !== argument ||
                hidden[4] !== "private" || hidden[5] !== false ||
                packet[2] !== 3 || packet[3] !== true || extras.length !== 12 ||
                extras[0] !== 7 || extras[1] !== "word" || extras[2] !== true || extras[3] !== null ||
                extras[4] !== argument || extras[5] !== packet[1][1] ||
                extras[6] !== 0 || extras[7] !== 27 || extras[8] !== false || extras[10] !== WorkerArray)
            {
                throw "worker input graph lost data, leases or identity";
            }
            var classes:Array = packet[0].classes;
            if (classes[0] !== WorkerArray || classes[1] !== ColorTransform || classes[2] !== extras[10])
            {
                throw "worker input graph lost the class token or its aliases";
            }
            classes.push(Ref);
            var list:WorkerArray = packet[0].authored as WorkerArray;
            if (list == null || list !== bridgeSnapshot.authored || list.ownerGraph !== packet ||
                list[0] !== "value" || list[1] !== list || list["alias"] !== packet[0] ||
                list.length !== 2 || list.label !== "initial")
            {
                throw "worker lost the Array subclass, its fields or graph identity";
            }
            list.label = "worker";
            list.push(3);
            var record:WorkerRecord = packet[0].record as WorkerRecord;
            if (record == null || record !== packet[0].recordAlias || record !== bridgeSnapshot.record ||
                record.ownerGraph !== packet || record.current() !== 11 || WorkerRecord.constructorRuns !== 1)
            {
                throw "worker lost the Object subclass, its fields or graph identity";
            }
            var updater:Function = packet[0].update as Function;
            var count:Function = packet[0].constructionCount as Function;
            if (updater == null || updater !== record.boundUpdate || updater !== retainedUpdate ||
                count == null || count() !== 1 || updater(record, int(packet[2])) !== record)
            {
                throw "worker lost a class method or its receiver";
            }
            var table:Table = packet[0].table as Table;
            if (getQualifiedClassName(argument) !== "flashvm::Ref" || getQualifiedClassName(other) !== "flashvm::Ref" ||
                getQualifiedClassName(table) !== "flashvm::Table")
            {
                throw "transferred resource lost its qualified class name";
            }
            checkTable(table);
            bridgeSnapshot.workerOnly = true;
            if (!("value" in argument) || !("value" in other) ||
                !("value" in packet[1][1]) || !("value" in extras[9]) || "missing" in argument)
            {
                throw "Ref membership must recognize the native property on every live argument";
            }
            var updated:int = int(pending.value) + delta;
            bridgeLease.value = updated;
            other.value = int(other.value) + int(packet[2]);
            packet[1][1].value = int(packet[1][1].value) + int(packet[2]);
            packet.push(argument);
            var tail:Ref = extras[9] as Ref;
            tail.value = int(tail.value) + int(packet[2]);
            packet.push(tail);
            var color:ColorTransform = extras[11] as ColorTransform;
            if (color == null || color !== packet[0].color || color.redOffset !== 9)
            {
                throw "ordinary ColorTransform lost its copy or graph identity";
            }
            color.redOffset += int(packet[2]);
            packet.push(color);
            var fresh:LazyWorkerArray = new LazyWorkerArray();
            fresh.push(packet, fresh);
            packet.push(fresh);
            delta = -1;
            return packet;
        }


        // EN: Try to read the owner display object in a distinct worker.
        // RU: Попытаться прочитать объект сцены владельца в отдельном потоке.
        public static function readOwnerDisplay():*
        {
            return localDisplay;
        }


        // EN: Return a class token to the owner, with no instance in the result.
        // RU: Вернуть токен класса владельцу без экземпляра в результате.
        public static function returnClass(builtin:Boolean):Class
        {
            return builtin ? Array : WorkerResultType;
        }


        // EN: Return a cyclic graph that refers to one new class from two records.
        // RU: Вернуть циклический граф со ссылками на новый класс из двух записей.
        public static function returnClassGraph():Array
        {
            var graph:Array = [WorkerGraphResultType, Boolean];
            graph.push({klass: graph[0], cycle: graph});
            return graph;
        }


        // EN: Snapshot keys while reading current entries through a bound native cursor.
        // RU: Снять снимок ключей, читая текущие записи через связанный нативный курсор.
        private static function checkTable(table:Table):void
        {
            var iterator:Function = table["iterator"];
            var cursor:Object = iterator();
            if (!("next" in cursor))
            {
                throw "Table iterator method is invisible to in";
            }
            var next:Function = cursor["next"];
            table[2] = 17;
            table[19] = 99;
            table["hole"] = undefined;
            if (!(23 in table) || !("23" in table) || !("hole" in table) ||
                !delete table[23] || 23 in table || table[23] !== undefined ||
                !("23" in table) || table["23"] !== "named" || !delete table["23"] ||
                "23" in table || !delete table["hole"])
            {
                throw "Table deletion mixed numeric and named keys";
            }
            var first:Array = next();
            var second:Array = cursor.next();
            var third:Array = next();
            if (first[0] !== 2 || first[1] !== 17 || second[0] !== 10 || second[1] !== 31 ||
                third[0] !== "tag" || third[1] !== "leased" || next() !== undefined)
            {
                throw "native Table iterator lost its keys or current values";
            }
        }

        // EN: Enroll the worker independently and enter a receive with no queued message.
        // RU: Подключить поток независимо и начать чтение, пока сообщений в очереди нет.
        public static function awaitPacket(ready:Ref):*
        {
            var input:Channel = Channel.open("/avm2-cells");
            input.send("cancel-worker");
            ready.value = true;
            var receive:Function = input.recv;
            return receive();
        }


        // EN: Acknowledge the worker's write from the owner with its original lease.
        // RU: Подтвердить запись потока со стороны владельца с исходной ссылкой.
        public static function sendBack():void
        {
            var returned:Ref = pending;
            var envelope:* = new CellEnvelope();
            var tag:String = "live";
            envelope[tag] = returned;
            if (!(tag in envelope) || envelope[tag] !== pending)
            {
                throw "static Ref lost its identity";
            }
            var key:String = "value";
            var ref:* = envelope[tag];
            if (ref[key] !== returned.value)
            {
                throw "computed Ref access lost its value";
            }
            try
            {
                throw new RangeError("relay");
            }
            catch (ack:RangeError)
            {
                wire.send(envelope[tag]);
            }
            if (!delete envelope[tag] || tag in envelope)
            {
                throw "dynamic slot was not removed";
            }
            trace("PASS AVM2 interface called a native Ref");
        }
    }
}

// EN: Keep the live reference in a dynamic instance until ownership is handed back.
// RU: Хранить живую ссылку в динамическом экземпляре до возврата владельцу.
dynamic class CellEnvelope
{
}
