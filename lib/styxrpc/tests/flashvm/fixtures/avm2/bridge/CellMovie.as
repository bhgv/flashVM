/* Copyright (c) 2026 bhgv
 * EN: Exchange live cells with a Limbo peer using an interface and native Channel.
 * RU: Обмениваться живыми ячейками с Limbo через интерфейс и нативный Channel.
 */
package bridge {
    import flash.display.MovieClip;
    import flashvm.Channel;
    import flashvm.Ref;

    public class CellMovie extends MovieClip {
        // EN: Mutate one cell from each VM and return the same lease.
        // RU: Изменить ячейку каждой VM и вернуть ту же аренду.
        public function CellMovie() {
            var wire:Channel = Channel.open("/avm2-cells");
            var own:Ref = new Ref(4);
            wire.send(own);
            wire.recv();
            var forward:Function = forwardChanges;
            wire.send(forward.call(null, own, 1));
            var incoming:* = wire.recv();
            var unrelated:* = {value: 7};
            if (!(incoming is Ref) || (unrelated is Ref) || (unrelated as Ref) != null) {
                throw "Ref cast is inconsistent";
            }
            var foreign:Ref = incoming as Ref;
            wire.send(true);
            var steps:Ref = wire.recv() as Ref;
            var actual:Array = [null, new CellDelta(steps)];
            var envelope:Object = new Object();
            envelope.cell = foreign;
            var returned:Ref;
            var cleaned:Boolean = false;
            try {
                throw foreign;
            } catch (captured:Ref) {
                actual[0] = captured;
                if (actual[0] !== envelope.cell) {
                    throw "Ref identity was lost in the argument list";
                }
                returned = forward.apply(null, actual) as Ref;
            } finally {
                cleaned = true;
            }
            if (!cleaned || returned !== foreign) {
                throw "Ref identity was lost in the catch";
            }
            wire.send(returned);
            trace("PASS AVM2 interface called a native Ref");
        }

        // EN: Sum remote values from the arguments Array and change the same live Ref.
        // RU: Сложить удалённые значения из arguments и изменить тот же живой Ref.
        private function forwardChanges(cell:Ref):Ref {
            var amount:Number = 0;
            for (var i:int = 1; i < arguments.length; i++) {
                amount += arguments[i];
            }
            if (arguments[0] !== cell || arguments.callee !== forwardChanges) {
                throw "The arguments array lost Ref or method identity";
            }
            var change:ICellChange = new CellChange();
            return change.increase(cell, amount);
        }
    }
}
