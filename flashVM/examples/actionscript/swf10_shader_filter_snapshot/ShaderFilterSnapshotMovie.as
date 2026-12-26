// Copyright (c) 2026 bhgv
// EN: Source-built PBJ validates the filter's private assignment snapshot.
// RU: PBJ из исходника проверяет частный снимок присваивания фильтра.
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.filters.ShaderFilter;
    import flash.geom.Point;
    import flash.geom.Rectangle;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderFilterSnapshotMovie extends MovieClip
    {
        public function ShaderFilterSnapshotMovie()
        {
            super();
            var source:BitmapData = new BitmapData(2, 1, false, 0xff000000);
            var target:BitmapData = new BitmapData(3, 1, false, 0xff000000);
            var shader:Shader = new Shader(program(false));
            var color:Array = [1, 0, 0, 1];
            shader.data.gain.value = color;
            var filter:ShaderFilter = new ShaderFilter(shader);

            // EN: Array mutation must not affect the captured execution state.
            // RU: Изменение массива не должно менять снятое состояние исполнения.
            color[0] = 0;
            color[1] = 1;
            var rect:Rectangle = new Rectangle(0, 0, 1, 1);
            target.applyFilter(source, rect, new Point(1.9, 0.9), filter);
            trace("original", filter.shader === shader, pixel(target, 0), pixel(target, 1), pixel(target, 2));
            filter.shader = shader;
            target.applyFilter(source, rect, new Point(0, 0), filter);
            trace("reassigned", pixel(target, 0), pixel(target, 1), pixel(target, 2));

            // EN: Replacing byteCode leaves the private program untouched.
            // RU: Замена byteCode не меняет частную программу.
            shader.byteCode = program(true);
            var white:BitmapData = new BitmapData(2, 1, false, 0xffffffff);
            var blue:BitmapData = new BitmapData(2, 1, false, 0xff0000ff);
            shader.data.secondary.input = white;
            target.applyFilter(source, rect, new Point(), filter);
            trace("old program", pixel(target, 0), pixel(target, 1));

            // EN: Secondary input binding is copied, not read from public Shader later.
            // RU: Привязка второго источника копируется, а не читается позднее из Shader.
            filter.shader = shader;
            shader.data.secondary.input = blue;
            target.applyFilter(source, rect, new Point(), filter);
            trace("old binding", pixel(target, 0), pixel(target, 1), shader.data.secondary.input === blue);
            filter.shader = shader;
            target.applyFilter(source, rect, new Point(), filter);
            trace("new binding", pixel(target, 0), pixel(target, 1));
        }


        // EN: Read ARGB as exact hexadecimal. / RU: Прочитать ARGB в точном hex.
        private function pixel(bitmap:BitmapData, x:int):String
        {
            return bitmap.getPixel32(x, 0).toString(16);
        }


        // EN: Emit a typed packed register declaration.
        // RU: Записать типизированное упакованное объявление регистра.
        private function parameter(b:ByteArray, q:int, channels:int, reg:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(q);
            b.writeByte(channels);
            b.writeShort(reg);
            b.writeByte(15 & (15 << (4 - channels)));
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Declare a four-component texture with an explicit wire index.
        // RU: Объявить четырёхкомпонентную текстуру с явным индексом формата.
        private function texture(b:ByteArray, index:int, name:String):void
        {
            b.writeByte(0xa3);
            b.writeByte(index);
            b.writeByte(4);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: First program copies a uniform; second samples secondary texture.
        // RU: Первая программа копирует uniform; вторая выбирает вторую текстуру.
        private function program(second:Boolean):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, second ? 2 : 4, 0, second ? "_OutCoord" : "gain");
            parameter(b, 2, 4, 1, "output");
            texture(b, 7, "primary");
            if (second)
            {
                texture(b, 2, "secondary");
                b.writeByte(0x30);
                b.writeShort(1);
                b.writeByte(0xf0);
                b.writeShort(0);
                b.writeByte(0x10);
                b.writeByte(2);
            }
            else
            {
                b.writeByte(0x1d);
                b.writeShort(1);
                b.writeByte(0xf3);
                b.writeShort(0);
                b.writeByte(0x1b);
                b.writeByte(0);
            }
            return b;
        }
    }
}
