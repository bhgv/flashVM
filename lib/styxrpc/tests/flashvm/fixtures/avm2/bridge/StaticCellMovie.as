// Copyright (c) 2026 bhgv
// EN: Exchange cells and schedule an extracted static method via Async.post.
// RU: Обменяться ячейками и запланировать извлечённый статический метод через Async.post.
package bridge
{
    import flash.display.MovieClip;
    import flashvm.Async;
    import flashvm.Channel;
    import flashvm.Ref;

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
            StaticCellRelay.pending = wire.recv() as Ref;
            Async.post(StaticCellRelay.sendBack);
        }
    }
}
