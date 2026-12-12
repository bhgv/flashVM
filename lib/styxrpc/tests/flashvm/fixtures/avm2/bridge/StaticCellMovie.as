// Copyright (c) 2026 bhgv
// EN: Carry a live cell through a timer, a static worker and an owner callback.
// RU: Передать живую ячейку через таймер, статический метод потока и обработчик владельца.
package bridge
{
    import flash.display.MovieClip;
    import flash.utils.setTimeout;
    import flashvm.Async;
    import flashvm.Channel;
    import flashvm.Ref;
    import flashvm.Task;
    import flashvm.TaskResult;

    public class StaticCellMovie extends MovieClip
    {
        private static var local:Ref;  // Independently writable cell that stays in FlashVM.
        private static var other:Ref;  // Second imported lease, separate from the package alias.

        // EN: Publish a local cell, then pass the imported lease to the owner callback.
        // RU: Опубликовать локальную ячейку и передать импортированную аренду вызову владельца.
        public function StaticCellMovie()
        {
            var wire:Channel = Channel.open("/avm2-cells");
            StaticCellRelay.wire = wire;
            var own:Ref = new Ref(4);
            var change:ICellChange = new CellChange();
            wire.send(own);
            wire.recv();
            wire.send(change.increase(own, 1));
            setTimeout(queueReply, 1, wire.recv() as Ref);
        }


        // EN: Launch with two remote leases, one local cell and ordinary graph data.
        // RU: Запустить поток с двумя удалёнными арендами, локальной ячейкой и обычным графом.
        private static function queueReply(lease:Ref):void
        {
            StaticCellRelay.retain(lease);
            StaticCellRelay.wire.send("second-worker-cell");
            other = StaticCellRelay.wire.recv() as Ref;
            local = new Ref(9);
            var packet:Array = [{alias: lease, label: "ordinary"}, [other, local], 3, true];
            packet[0].cycle = packet;
            StaticCellRelay.delta = 50;
            var task:Task = Async.run(StaticCellRelay.updateCell, lease, other, packet,
                7, "word", true, null, lease, local, 0, 27, false);
            packet[2] = 100;
            StaticCellRelay.delta = 80;
            task.onDone(workerFinished);
        }


        // EN: Verify the detached result and the unchanged owner-local scalar before replying.
        // RU: Сверить результат потока и локальное число владельца перед ответом.
        private static function workerFinished(result:TaskResult):void
        {
            if (!result.done || result.status !== 0 || StaticCellRelay.delta !== 80 ||
                StaticCellRelay.pending.value !== 57 || other.value !== 14 || local.value !== 12)
            {
                throw "static worker snapshot mismatch";
            }
            var packet:Array = result.value as Array;
            if (packet[0].alias !== packet[4] || packet[0].cycle !== packet ||
                packet[0].label !== "ordinary" || packet[2] !== 3 || packet[3] !== true ||
                packet[1][0].value !== 14 || packet[1][1].value !== 12 || packet[4].value !== 57)
            {
                throw "returned graph lost data, leases or identity";
            }
            packet[1][1].value = 13;
            if (local.value !== 13)
            {
                throw "returned local lease no longer points at the original cell";
            }
            StaticCellRelay.wire.send(packet[1][0]);
            Async.post(StaticCellRelay.sendBack);
        }
    }
}
