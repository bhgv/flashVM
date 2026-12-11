// Copyright (c) 2026 bhgv
// EN: Read and transform Unicode through a Limbo-owned live reference.
// RU: Прочитать и преобразовать Unicode через живую ссылку Limbo.
package bridge
{
    import flash.display.MovieClip;
    import flash.display.GradientType;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.geom.Matrix;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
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
            var packet:ByteArray = new ByteArray();
            packet.endian = Endian.LITTLE_ENDIAN;
            var tick:Date = new Date(Number(number.value) * 1000);
            var record:Object = {text:String(text.value), tick:tick, sameTick:tick};
            record.self = record;
            packet.writeObject(record);
            packet.compress();
            packet.uncompress();
            var snapshot:Object = packet.readObject();
            var receivedTick:Date = snapshot.tick as Date;
            if (snapshot.self !== snapshot || receivedTick == null || receivedTick !== snapshot.sameTick)
            {
                throw new Error("AMF lost the cycle or Date identity");
            }
            var meter:Shape = new Shape();
            var width:Number = receivedTick.getTime() / 1000;
            var gradient:Matrix = new Matrix();
            gradient.createGradientBox(width, 1);
            meter.graphics.beginGradientFill(GradientType.LINEAR, [0, 0xffffff], [1, 1], [0, 255], gradient);
            meter.graphics.drawRect(0, 0, width, 1);
            meter.graphics.endFill();
            var staging:Sprite = new Sprite();
            staging.addChild(meter);
            addChildAt(meter, 0);
            if (staging.numChildren != 0 || getChildAt(0) !== meter)
            {
                throw new Error("Display transfer lost the meter");
            }
            var restoredAmount:Number = meter.width;
            var fields:Array = String(snapshot.text).split(/:/);
            // EN: Normalize the label through an AS3 replacement callback.
            // RU: Привести метку к верхнему регистру через обработчик замены AS3.
            var label:String = String(fields[0]).replace(/^[a-z]+$/, function(value:String, offset:int, input:String):String
            {
                return value.toUpperCase();
            });
            var payload:* = fields[1];
            var splitAt:int = payload["scalarOffset"](2);
            var amount:Number = Number(payload.slice(splitAt));
            // EN: Type-filter both leases without dereferencing their values.
            // RU: Отобрать обе аренды по типу, сохранив ссылки.
            var leases:Array = [false, number, text].filter(function(item:*, index:uint, source:Array):Boolean
            {
                return item is Ref;
            });
            // EN: Read the peer's live cells inside the AS3 comparator.
            // RU: Читать живые ячейки партнёра прямо в компараторе AS3.
            var textFirst:Function = function(left:Ref, right:Ref):Number
            {
                return Number(typeof right.value == "string") - Number(typeof left.value == "string");
            };
            var permutation:Array = leases.sort(textFirst, Array.RETURNINDEXEDARRAY);
            if (permutation[0] != 1 || leases[0] !== number)
            {
                throw new Error("Index sort changed the original leases");
            }
            leases.sort(textFirst);
            if (leases.indexOf(text) != 0 || leases.lastIndexOf(number) != 1)
            {
                throw new Error("Array did not retain the incoming leases");
            }
            // EN: Write through each lease and return it for the peer to check the alias.
            // RU: Записать через каждую аренду и вернуть её для сверки связи.
            var updated:Array = leases.map(function(item:*, index:uint, source:Array):Ref
            {
                var cell:Ref = item as Ref;
                if (cell === text)
                {
                    cell.value = label + ":" + payload.slice(0, splitAt);
                }
                else
                {
                    cell.value = Math.max(0, restoredAmount + amount);
                }
                return cell;
            });
            // EN: Send the original leases back to DisVM in order.
            // RU: Отправить исходные аренды обратно в DisVM по порядку.
            updated.forEach(function(item:*, index:uint, source:Array):void
            {
                wire.send(item);
            });
            trace("PASS AVM2 text updated a native Ref");
        }
    }
}
