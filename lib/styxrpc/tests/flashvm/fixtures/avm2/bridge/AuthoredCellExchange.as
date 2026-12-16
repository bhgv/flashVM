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
        // EN: Publish a class slot, observe a peer clear and return a checked replacement.
        // RU: Опубликовать слот класса, увидеть удалённое обнуление и вернуть проверенную замену.
        public static function check(port:Channel):void
        {
            var source:FixedCellOwner = new FixedCellOwner();
            source.linked = new FixedCellOwner();
            source.linked.amount = 7;
            var original:Ref = new Ref(source, "linked");
            port.send("authored-avm2-cell");
            port.send(original);
            var echoed:Ref = port.recv() as Ref;
            if (echoed == null || echoed.value !== null || source.linked !== null)
            {
                throw "peer clear did not reach the authored slot";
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
            if (!rejected || original.value !== null)
            {
                throw "returned lease did not keep its exact class constraint";
            }
            var replacement:FixedCellOwner = new FixedCellOwner();
            replacement.amount = 7;
            echoed.value = replacement;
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
            if (port.recv() !== true || original.value.amount !== 13)
            {
                throw "the returned registry lease lost the worker replacement";
            }
            trace("PASS AVM2 authored Styx cell");
        }
    }
}
