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
        public static var delta:int = 2;            // Scalar copied at launch, then written in each VM.


        // EN: Keep one lease in both a package and a class slot.
        // RU: Сохранить одну аренду в слоте пакета и в поле класса.
        public static function retain(lease:Ref):void
        {
            bridgeLease = lease;
            pending = lease;
        }


        // EN: Verify the three aliases and update their shared Limbo cell.
        // RU: Сверить три ссылки и обновить их общую ячейку Limbo.
        public static function updateCell(argument:Ref):int
        {
            if (pending !== argument || bridgeLease !== argument)
            {
                throw "static, package and argument Ref identities differ";
            }
            var updated:int = int(pending.value) + delta;
            bridgeLease.value = updated;
            delta = -1;
            return updated;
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
