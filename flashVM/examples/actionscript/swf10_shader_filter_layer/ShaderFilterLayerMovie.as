/* Copyright (c) 2026 bhgv
 * EN: Source-built scene filter snapshot, mixed ordered filters and GC probe.
 * RU: Снимок фильтра сцены из исходника, порядок смешанных фильтров и GC.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.events.Event;
    import flash.filters.ColorMatrixFilter;
    import flash.filters.ShaderFilter;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderFilterLayerMovie extends MovieClip
    {
        private var layer:MovieClip;    // EN: Unfiltered parent. / RU: Родитель без фильтра.
        private var square:MovieClip;   // EN: Filtered child. / RU: Дочерний объект с фильтром.
        private var age:int = 0;         // EN: Frame age. / RU: Возраст в кадрах.


        // EN: Create one source rectangle and test assignments before frame collection.
        // RU: Создать прямоугольник и проверить присваивания до сборки мусора кадра.
        public function ShaderFilterLayerMovie()
        {
            super();
            layer = new MovieClip();
            square = new MovieClip();
            addChild(layer);
            layer.addChild(square);
            square.graphics.beginFill(0xff0000);
            square.graphics.drawRect(2, 1, 3, 2);
            square.graphics.endFill();

            var shader:Shader = new Shader(program(false));
            shader.data.gain.value = [1, 0, 0, 1];
            var filter:ShaderFilter = new ShaderFilter(shader);
            filter.leftExtension = 1;
            filter.rightExtension = -1;
            shader.data.gain.value = [0, 1, 0, 1];
            var list:Array = [filter];
            square.filters = list;
            list.pop();
            filter.leftExtension = 0;
            filter.shader = shader;

            // EN: The retained layer uses the filter's private red snapshot.
            // RU: Удержанный слой использует закрытый красный снимок фильтра.
            var copy:ShaderFilter = square.filters[0];
            trace("snapshot", square.cacheAsBitmap, square.filters.length, copy !== filter,
                copy.shader !== shader, copy.shader.data.gain.value[0], copy.leftExtension, copy.rightExtension);
            pixels("red", layer);
            copy.shader.data.gain.value = [0, 0, 1, 1];
            copy.shader = copy.shader;
            copy.rightExtension = 0;
            pixels("getter detached", layer);

            // EN: A matrix after PBJ swaps blue and green; reversing order differs.
            // RU: Матрица после PBJ меняет синий на зелёный; обратный порядок иной.
            var matrix:ColorMatrixFilter = new ColorMatrixFilter([
                1,0,0,0,0, 0,0,1,0,0, 0,1,0,0,0, 0,0,0,1,0
            ]);
            square.filters = [copy, matrix];
            trace("ordered", square.filters.length, square.filters[0] is ShaderFilter,
                square.filters[1] is ColorMatrixFilter);
            pixels("green", layer);
            square.filters = [matrix, copy];
            pixels("blue", layer);

            // EN: Reject an unbound second declared texture before altering the old list.
            // RU: Отвергнуть непривязанную вторую текстуру до изменения списка.
            try
            {
                square.filters = [matrix, new ShaderFilter(new Shader(program(true)))];
                trace("unexpected second texture");
            }
            catch (e:Error)
            {
                trace("rejected", square.filters.length, square.filters[1] is ShaderFilter);
            }
            addEventListener(Event.ENTER_FRAME, onFrame);
        }


        // EN: Read pixels across expanded and removed edges from detached drawing.
        // RU: Прочитать пиксели на расширенных и удалённых краях независимого рисования.
        private function pixels(label:String, source:MovieClip):void
        {
            var bitmap:BitmapData = new BitmapData(8, 4, true, 0);
            bitmap.draw(source);
            trace(label, bitmap.getPixel32(0, 1).toString(16), bitmap.getPixel32(1, 1).toString(16),
                bitmap.getPixel32(2, 1).toString(16), bitmap.getPixel32(3, 1).toString(16),
                bitmap.getPixel32(4, 1).toString(16), bitmap.getPixel32(5, 1).toString(16));
            bitmap.dispose();
        }


        // EN: The host runs GC between ticks; access only the scene after two frames.
        // RU: Хост запускает GC между тиками; после двух кадров читать только сцену.
        private function onFrame(event:Event):void
        {
            ++age;
            if (age == 2)
            {
                var copy:ShaderFilter = square.filters[1];
                trace("after gc", copy.shader.data.gain.value[2], copy.leftExtension, square.cacheAsBitmap);
                pixels("after gc pixels", layer);
                square.filters = [];
                trace("cleared", square.filters.length, square.cacheAsBitmap);
                pixels("unfiltered", layer);
                // EN: The declared primary input is supplied by the isolated layer,
                // not the unrelated BitmapData assigned to the public ShaderInput.
                // RU: Основной вход задаёт отдельный слой, а не посторонний
                // BitmapData, присвоенный публичному ShaderInput.
                var sample:Shader = new Shader(sampleProgram());
                sample.data.primary.input = new BitmapData(1, 1, false, 0xff00ff00);
                var sampled:ShaderFilter = new ShaderFilter(sample);
                sampled.leftExtension = 1;
                square.filters = [sampled];
                var readback:ShaderFilter = square.filters[0];
                trace("primary", readback.shader.data.primary.index, readback.shader.data.primary.channels,
                    readback.shader.data.primary.input == null);
                pixels("sampled", layer);
                square.filters = [readback];
                pixels("sampled readback", layer);
                removeEventListener(Event.ENTER_FRAME, onFrame);
            }
        }


        // EN: Append a packed four-cell parameter declaration with its qualifier.
        // RU: Добавить упакованное четырёхъячеечное объявление с квалификатором.
        private function parameter(b:ByteArray, qualifier:int, register:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(qualifier);
            b.writeByte(4);
            b.writeShort(register);
            b.writeByte(15);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Append a four-channel texture declaration at a specified wire index.
        // RU: Добавить четырёхканальную текстуру по заданному индексу формата.
        private function texture(b:ByteArray, index:int, name:String):void
        {
            b.writeByte(0xa3);
            b.writeByte(index);
            b.writeByte(4);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Emit nearest sampling from the actual source with implicit XY.
        // RU: Записать ближайшую выборку из настоящего источника с неявными XY.
        private function sampleProgram():ByteArray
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
            parameter(b, 2, 1, "output");
            texture(b, 7, "primary");
            b.writeByte(0x30);
            b.writeShort(1);
            b.writeByte(0xf0);
            b.writeShort(0);
            b.writeByte(0x10);
            b.writeByte(7);
            return b;
        }


        // EN: Emit a finite PBJ program copying uniform gain to RGBA output.
        // RU: Записать конечный PBJ, копирующий параметр gain в выход RGBA.
        private function program(second:Boolean):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 0, "gain");
            parameter(b, 2, 1, "output");
            texture(b, 7, "primary");
            if (second)
            {
                texture(b, 2, "secondary");
            }
            b.writeByte(0x1d);
            b.writeShort(1);
            b.writeByte(0xf3);
            b.writeShort(0);
            b.writeByte(0x1b);
            b.writeByte(0);
            return b;
        }
    }
}
