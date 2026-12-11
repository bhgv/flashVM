// Copyright (c) 2026 bhgv
// EN: Read and transform Unicode through a Limbo-owned live reference.
// RU: Прочитать и преобразовать Unicode через живую ссылку Limbo.
package bridge
{
    import flash.display.MovieClip;
    import flashvm.Channel;
    import flashvm.Ref;

    public class TextCellMovie extends MovieClip
    {
        // EN: Return the text and numeric leases after writes through both.
        // RU: Вернуть строковую и числовую аренды после записи через обе.
        public function TextCellMovie()
        {
            var wire:Channel = Channel.open("/avm2-cells");
            var own:Ref = new Ref(4);
            wire.send(own);
            wire.recv();
            own.value = Number(own.value) + 1;
            wire.send(own);

            var number:Ref = wire.recv() as Ref;
            wire.send("text");
            var text:Ref = wire.recv() as Ref;
            var fields:Array = String(text.value).split(":");
            var payload:* = fields[1];
            var splitAt:int = payload["scalarOffset"](2);
            var amount:Number = Number(payload.slice(splitAt));
            text.value = String(fields[0]).toUpperCase() + ":" + payload.slice(0, splitAt);
            number.value = Math.max(0, Number(number.value) + amount);
            wire.send(text);
            wire.send(number);
            trace("PASS AVM2 text updated a native Ref");
        }
    }
}
