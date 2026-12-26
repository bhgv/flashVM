// Copyright (c) 2026 bhgv
// [GC:] EN: Retain a parameter graph across explicit collections.
// RU: Удержать граф параметров через явные сборки мусора.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderData;
    import flash.display.ShaderParameter;
    import flash.display.ShaderInput;
    import flash.events.Event;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderGCMovie extends MovieClip
    {
        private var retained:Shader;
        private var ticks:int;


        // EN: Make source bytes, then leave only the Shader as the root.
        // RU: Сформировать байты, оставив только Shader корнем.
        public function ShaderGCMovie()
        {
            super();
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa1);
            b.writeByte(1);
            b.writeByte(1);
            b.writeShort(0);
            b.writeByte(8);
            b.writeUTFBytes("amount");
            b.writeByte(0);
            b.writeByte(0xa2);
            b.writeByte(1);
            b.writeUTFBytes("defaultValue");
            b.writeByte(0);
            b.endian = Endian.BIG_ENDIAN;
            b.writeFloat(6);
            b.writeByte(0xa3);
            b.writeByte(3);
            b.writeByte(4);
            b.writeUTFBytes("image");
            b.writeByte(0);
            retained = new Shader(b);
            retained.data.image.input = {marker:"retained"};
            addEventListener(Event.EXIT_FRAME, verify);
            trace("created", retained.data.amount.value[0]);
        }


        // [GC:] EN: Read child arrays and the input only after another tick.
        // RU: Прочитать массивы и input только после следующего такта.
        private function verify(event:Event):void
        {
            ticks++;
            if (ticks != 2)
            {
                return;
            }
            var p:ShaderParameter = retained.data.amount;
            var input:ShaderInput = retained.data.image;
            trace("retained", p.value[0], p.defaultValue[0],
                p.value === p.defaultValue, input.input.marker);
            retained = null;
            removeEventListener(Event.EXIT_FRAME, verify);
        }
    }
}
