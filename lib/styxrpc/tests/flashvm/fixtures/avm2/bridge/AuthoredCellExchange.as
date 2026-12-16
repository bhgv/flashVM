// Copyright (c) 2026 bhgv
// EN: Exchange an authored cell with DisVM and use the returned typed lease.
// RU: Обменяться классовой ячейкой с DisVM и использовать возвращённую аренду.
package bridge
{
    import flashvm.Async;
    import flashvm.Channel;
    import flashvm.Ref;
    import flashvm.Task;
    import flashvm.TaskResult;


    public final class AuthoredCellExchange
    {
        // EN: Publish a class slot, have a peer reinstall an older graph and use the exact typed lease.
        // RU: Опубликовать слот класса, получить старый граф от другого процесса и использовать точную аренду.
        public static function check(port:Channel):void
        {
            var source:FixedCellOwner = new FixedCellOwner();
            source.linked = new FixedCellOwner();
            source.linked.amount = 7;
            source.linked.linked = source.linked;
            source.linked.secondLink = source.linked;
            var note:String = "Я\u0000";
            while (note.length < 16384)
            {
                note += note;
            }
            source.linked.note = note;
            var original:Ref = new Ref(source, "linked");
            port.send("authored-avm2-cell");
            port.send(original);
            if (port.recv() !== true)
            {
                throw "peer did not read the initial graph";
            }
            var replacement:FixedCellOwner = new FixedCellOwner();
            replacement.amount = 37;
            original.value = replacement;
            port.send(true);
            var echoed:Ref = port.recv() as Ref;
            var restored:FixedCellOwner = echoed == null ? null : echoed.value as FixedCellOwner;
            if (!restored || restored.amount !== 7 || restored.linked !== restored ||
                restored.secondLink !== restored || restored.note !== note || source.linked.amount !== 7)
            {
                throw "peer replacement did not restore the typed cyclic graph";
            }
            var rejected:Boolean = false;
            try
            {
                echoed.value = {};
            }
            catch (error:TypeError)
            {
                rejected = error.errorID === 1034;
            }
            if (!rejected || original.value.amount !== 7)
            {
                throw "returned lease did not keep its exact class constraint";
            }
            var task:Task = Async.run(FixedCellOwner.changeLink, echoed);
            var reply:TaskResult = task.poll();
            while (!reply.done)
            {
                reply = task.poll();
            }
            if (reply.status !== 0 || !(reply.value is Ref) || source.linked.amount !== 13)
            {
                throw "the worker lost the published class lease";
            }
            port.send(reply.value);
            checkOffer(original, port);
            checkRemote(port);
            if (port.recv() !== true || original.value.amount !== 51)
            {
                throw "the returned registry lease lost the worker replacement";
            }
            trace("PASS AVM2 authored Styx cell");
        }


        // EN: Receive detached data, demonstrate type and revision checks, then commit a new graph.
        // RU: Принять отделённые данные, проверить тип и ревизию, затем записать новый граф.
        private static function checkOffer(original:Ref, port:Channel):void
        {
            if (port.recv() !== true)
            {
                throw "Limbo did not stage a new authored graph";
            }
            var receipt:Object = original.recvOffer();
            var rejected:Boolean = false;
            try
            {
                original.commitOffer(receipt, receipt.value);
            }
            catch (error:TypeError)
            {
                rejected = error.errorID === 1034;
            }
            if (!rejected || original.value.amount !== 13 || original.recvOffer() !== null)
            {
                throw "a raw object bypassed the typed replacement";
            }
            var next:FixedCellOwner = original.value as FixedCellOwner;
            next.amount = 17;
            original.value = next;
            next.amount = 51;
            if (original.commitOffer(receipt, next))
            {
                throw "stale proposal overwrote a newer authored value";
            }
            port.send(true);
            if (port.recv() !== true)
            {
                throw "Limbo did not renew the proposal";
            }
            receipt = original.recvOffer();
            var proposed:Object = receipt.value;
            var expected:Boolean = false;
            for (var key:String in proposed)
            {
                if (proposed[key] === 51)
                {
                    expected = true;
                    next.amount = proposed[key];
                }
            }
            if (!expected || !original.commitOffer(receipt, next) ||
                original.commitOffer(receipt, next) || original.value.amount !== 51)
            {
                throw "typed commit did not install the new complete object";
            }
            port.send(true);
        }


        // EN: Read copied slots from a peer-owned frame and replay the whole snapshot.
        // RU: Прочитать слоты кадра другого процесса и вернуть полный снимок.
        private static function checkRemote(port:Channel):void
        {
            var remote:Ref = port.recv() as Ref;
            var saved:Object = remote.value;
            var data:Object = saved.data;
            var amount:String = null;
            var aliases:int = 0;
            var noteKey:String = null;
            for (var key:String in data)
            {
                if (data[key] === 7)
                {
                    amount = key;
                }
                if (data[key] === data)
                {
                    ++aliases;
                }
                if (data[key] is String && data[key].length === 16384 && data[key].charCodeAt(1) === 0)
                {
                    noteKey = key;
                }
            }
            if (amount === null || aliases !== 2 || noteKey === null)
            {
                throw "remote authored graph did not expose its data and cycle";
            }
            data[amount] = 90;
            port.send(true);
            if (port.recv() !== true || remote.value.data[amount] !== 37)
            {
                throw "remote read missed creator's second snapshot";
            }
            remote.value = saved;
            if (remote.value.data[amount] !== 7)
            {
                throw "replayed snapshot did not preserve the original bytes";
            }
            data = remote.value.data;
            data[amount] = 91;
            data[noteKey] = data[noteKey].substr(0, 2);
            if (!remote.offer(data) || remote.value.data[amount] !== 7)
            {
                throw "FlashVM did not stage its detached proposal";
            }
            port.send(true);
            if (port.recv() !== true || remote.value.data[amount] !== 91)
            {
                throw "Limbo did not commit the proposed graph";
            }
        }
    }
}
