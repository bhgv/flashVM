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
            if (returned !== pending)
            {
                throw "static Ref lost its identity";
            }
            wire.send(returned);
            trace("PASS AVM2 interface called a native Ref");
        }
    }
}
