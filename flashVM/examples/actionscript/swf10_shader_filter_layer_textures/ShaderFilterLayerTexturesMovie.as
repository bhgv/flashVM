// Copyright (c) 2026 bhgv
// EN: Source-built multi-texture scene assignment and independent getter.
// RU: Сцена с несколькими текстурами из исходника и независимый getter.
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.events.Event;
    import flash.filters.ShaderFilter;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderFilterLayerTexturesMovie extends MovieClip
    {
        private var layer:MovieClip;  // EN: Filtered geometry. / RU: Геометрия с фильтром.
        private var age:int = 0;      // EN: Frames since construction. / RU: Кадры после создания.


        public function ShaderFilterLayerTexturesMovie()
        {
            super();
            layer = new MovieClip();
            addChild(layer);
            layer.graphics.beginFill(0x00ff00);
            layer.graphics.drawRect(2, 1, 2, 1);
            layer.graphics.endFill();

            var shader:Shader = new Shader(program());
            var image:BitmapData = new BitmapData(2, 1, true, 0xffff0000);
            image.setPixel32(1, 0, 0xff0000ff);
            shader.data.secondary.input = image;
            var scalar:Vector.<Number> = new Vector.<Number>(1);
            scalar[0] = 0.25;
            shader.data.scalar.width = 1;
            shader.data.scalar.height = 1;
            shader.data.scalar.input = scalar;

            // EN: Capture after filter construction, but before later mutations.
            // RU: Снимок после создания фильтра, но до дальнейших изменений.
            var filter:ShaderFilter = new ShaderFilter(shader);
            image.setPixel32(0, 0, 0xffffff00);
            filter.rightExtension = 1;
            layer.filters = [filter];
            image.setPixel32(0, 0, 0xffffffff);
            image.dispose();
            scalar[0] = 9;
            pixels("captured");

            var copy:ShaderFilter = layer.filters[0];
            var bytes:ByteArray = copy.shader.data.secondary.input as ByteArray;
            var one:ByteArray = copy.shader.data.scalar.input as ByteArray;
            trace("getter", copy.shader.data.primary.input == null,
                copy.shader.data.secondary.width, copy.shader.data.secondary.height,
                bytes.endian, bytes.length, one.readFloat());
            trace("cells", bytes.readFloat(), bytes.readFloat(), bytes.readFloat(), bytes.readFloat());
            bytes.position = 0;
            bytes.writeFloat(0);
            bytes.writeFloat(1);
            bytes.writeFloat(1);
            bytes.writeFloat(1);
            pixels("getter detached");
            layer.filters = [copy];
            pixels("reassigned");
            bytes.position = 0;
            bytes.writeFloat(1);

            // EN: Missing declared input must not replace the previous layer.
            // RU: Отсутствующий объявленный вход не заменяет прежний слой.
            var bad:Shader = new Shader(program());
            bad.data.secondary.input = new BitmapData(2, 1, false, 0);
            try
            {
                layer.filters = [new ShaderFilter(bad)];
                trace("unexpected missing input");
            }
            catch (e:ArgumentError)
            {
                trace("missing rejected", layer.filters.length);
            }
            pixels("after rejection");
            addEventListener(Event.ENTER_FRAME, onFrame);
        }


        // EN: Observe a renderer result, not a value from the input descriptor.
        // RU: Прочитать результат растеризации, а не значение дескриптора входа.
        private function pixels(label:String):void
        {
            var raster:BitmapData = new BitmapData(6, 3, true, 0);
            raster.draw(this);
            trace(label, raster.getPixel32(1, 1).toString(16), raster.getPixel32(2, 1).toString(16),
                raster.getPixel32(3, 1).toString(16), raster.getPixel32(4, 1).toString(16));
            raster.dispose();
        }


        // EN: Only the retained layer survives the host GC between ticks.
        // RU: Между тиками после GC остаётся только удержанный слой.
        private function onFrame(event:Event):void
        {
            ++age;
            if (age == 2)
            {
                var copy:ShaderFilter = layer.filters[0];
                var bytes:ByteArray = copy.shader.data.secondary.input as ByteArray;
                trace("after gc", bytes.readFloat(), bytes.readFloat(), bytes.readFloat(),
                    copy.shader.data.scalar.width);
                pixels("after gc pixels");
                layer.filters = [];
                pixels("cleared");
                removeEventListener(Event.ENTER_FRAME, onFrame);
            }
        }


        // EN: Write a texture declaration with arbitrary wire index and arity.
        // RU: Записать объявление текстуры с произвольным индексом и арностью.
        private function texture(b:ByteArray, index:int, channels:int, name:String):void
        {
            b.writeByte(0xa3);
            b.writeByte(index);
            b.writeByte(channels);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Primary index 7 is declared first; sample index 2 instead.
        // The third declaration is required even if not sampled in this program.
        // RU: Основной индекс 7 объявлен первым; выбирается индекс 2.
        // Третье объявление обязательно даже без выборки в этой программе.
        private function program():ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            b.writeByte(0xa1);
            b.writeByte(1);
            b.writeByte(2);
            b.writeShort(0);
            b.writeByte(12);
            b.writeUTFBytes("_OutCoord");
            b.writeByte(0);
            b.writeByte(0xa1);
            b.writeByte(2);
            b.writeByte(4);
            b.writeShort(1);
            b.writeByte(15);
            b.writeUTFBytes("output");
            b.writeByte(0);
            texture(b, 7, 4, "primary");
            texture(b, 2, 4, "secondary");
            texture(b, 19, 1, "scalar");
            b.writeByte(0x30);
            b.writeShort(1);
            b.writeByte(0xf0);
            b.writeShort(0);
            b.writeByte(0x10);
            b.writeByte(2);
            return b;
        }
    }
}
