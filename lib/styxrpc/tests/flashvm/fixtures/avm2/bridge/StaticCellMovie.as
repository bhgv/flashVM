// Copyright (c) 2026 bhgv
// EN: Carry a live cell through setTimeout and an extracted method via Async.post.
// RU: Передать живую ячейку через setTimeout и вызвать извлечённый метод через Async.post.
package bridge
{
    import flash.display.MovieClip;
    import flash.utils.setTimeout;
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
            setTimeout(queueReply, 1, wire.recv() as Ref);
        }


        // EN: Keep the received lease in the static slot before posting the reply.
        // RU: Сохранить полученную аренду в статическом слоте перед отложенным ответом.
        private static function queueReply(lease:Ref):void
        {
            StaticCellRelay.pending = lease;
            Async.post(StaticCellRelay.sendBack);
        }
    }
}
