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


        // EN: Launch the static method with lease both in a class field and as an argument.
        // RU: Запустить статический метод, передав lease в поле класса и как аргумент.
        private static function queueReply(lease:Ref):void
        {
            StaticCellRelay.pending = lease;
            StaticCellRelay.delta = 50;
            var task:Task = Async.run(StaticCellRelay.updateCell, lease);
            StaticCellRelay.delta = 80;
            task.onDone(workerFinished);
        }


        // EN: Verify the detached result and the unchanged owner-local scalar before replying.
        // RU: Сверить результат потока и локальное число владельца перед ответом.
        private static function workerFinished(result:TaskResult):void
        {
            if (!result.done || result.status !== 0 || result.value !== 57 ||
                StaticCellRelay.delta !== 80 || StaticCellRelay.pending.value !== 57)
            {
                throw "static worker snapshot mismatch";
            }
            Async.post(StaticCellRelay.sendBack);
        }
    }
}
