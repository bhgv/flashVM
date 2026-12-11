// Copyright (c) 2026 bhgv
// EN: Keep the live channel and returned Ref in class slots across an owner callback.
// RU: Хранить живой канал и возвращаемый Ref в слотах класса между вызовами владельца.
package bridge
{
    import flashvm.Channel;
    import flashvm.Ref;

    public final class StaticCellRelay
    {
        public static var wire:Channel;              // Mounted StyxRPC channel.
        public static var pending:Ref;               // Limbo lease held until the callback.
        private static var change:ICellChange = new CellChange(); // Interface dispatch on the owner.


        // EN: Write through the Limbo lease and acknowledge it from the scheduled call.
        // RU: Записать через аренду Limbo и подтвердить её из запланированного вызова.
        public static function sendBack():void
        {
            var returned:Ref = change.increase(pending, 50);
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
