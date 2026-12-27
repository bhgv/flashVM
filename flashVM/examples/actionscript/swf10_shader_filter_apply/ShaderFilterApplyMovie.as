// Copyright (c) 2026 bhgv
// EN: Source-built PBJ as a synchronous bitmap filter with implicit input.
// RU: PBJ из исходника как синхронный фильтр растра с неявным входом.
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


    public final class ShaderFilterApplyMovie extends MovieClip
    {
        public function ShaderFilterApplyMovie()
        {
            super();
            var source:BitmapData = new BitmapData(2, 1, true, 0xffff0000);
            source.setPixel32(1, 0, 0xff00ff00);
            var target:BitmapData = new BitmapData(3, 2, true, 0xff0000ff);
            var shader:Shader = new Shader(program(4, false, true));
            var filter:ShaderFilter = new ShaderFilter(shader);

            // EN: The first texture is the source, not a required assigned input.
            // RU: Первая текстура — исходный растр, присваивать вход не требуется.
            target.applyFilter(source, source.rect, new Point(1, 0), filter);
            trace("border", pixel(target, 0, 0), pixel(target, 1, 0),
                pixel(target, 2, 0), pixel(target, 2, 1));

            shader = new Shader(program(4, false, false));
            filter.shader = shader;
            var other:BitmapData = new BitmapData(2, 1, false, 0xffffffff);
            shader.data.image.input = other;
            target.applyFilter(source, source.rect, new Point(-1, 1), filter);
            trace("clip", pixel(target, 0, 1), pixel(target, 1, 1),
                shader.data.image.input === other);

            // EN: Transpose a self-aliased bitmap using an immutable snapshot.
            // RU: Транспонировать растр на месте по неизменному снимку.
            var square:BitmapData = new BitmapData(2, 2, false, 0);
            square.setPixel32(0, 0, 0xffff0000);
            square.setPixel32(1, 0, 0xff00ff00);
            square.setPixel32(0, 1, 0xff0000ff);
            square.setPixel32(1, 1, 0xffffffff);
            filter.shader = new Shader(program(4, true, true));
            square.applyFilter(square, square.rect, new Point(), filter);
            trace("alias", pixel(square, 0, 0), pixel(square, 1, 0),
                pixel(square, 0, 1), pixel(square, 1, 1));

            // EN: Nonzero-origin subrectangles still require historical verification.
            // RU: Подобласти с ненулевым origin требуют исторической проверки.
            try
            {
                square.applyFilter(square, new Rectangle(1, 0, 1, 1), new Point(), filter);
                trace("unexpected rect");
            }
            catch (e:Error)
            {
                trace("rect blocked", pixel(square, 1, 0));
            }
            // EN: Extend asymmetrically around the original source origin.
            // RU: Несимметрично расширить вокруг исходного начала координат.
            filter.shader = new Shader(program(4, false, false));
            filter.leftExtension = 1;
            filter.topExtension = 1;
            filter.rightExtension = 2;
            filter.bottomExtension = 1;
            var expanded:BitmapData = new BitmapData(6, 4, true, 0xff0000ff);
            expanded.applyFilter(source, source.rect, new Point(2, 1), filter);
            trace("extended", pixel(expanded, 0, 1), pixel(expanded, 1, 1),
                pixel(expanded, 2, 1), pixel(expanded, 3, 1), pixel(expanded, 4, 1),
                pixel(expanded, 2, 0), pixel(expanded, 2, 2), pixel(expanded, 2, 3));

            // EN: Clip the enlarged grid without moving the shader's coordinates.
            // RU: Отсечь расширенную сетку без сдвига координат шейдера.
            target.fillRect(target.rect, 0xff0000ff);
            target.applyFilter(source, source.rect, new Point(), filter);
            trace("extended clip", pixel(target, 0, 0), pixel(target, 1, 0),
                pixel(target, 2, 0), pixel(target, 0, 1));

            // EN: Negative extension removes the first original column.
            // RU: Отрицательное расширение убирает первый исходный столбец.
            filter.leftExtension = -1;
            filter.topExtension = 0;
            filter.rightExtension = 0;
            filter.bottomExtension = 0;
            target.fillRect(target.rect, 0xff0000ff);
            target.applyFilter(source, source.rect, new Point(), filter);
            trace("crop", pixel(target, 0, 0), pixel(target, 1, 0), pixel(target, 2, 0));

            // EN: Empty output must not publish any pixels.
            // RU: Пустой выход не должен публиковать пиксели.
            filter.leftExtension = -2;
            target.applyFilter(source, source.rect, new Point(), filter);
            trace("empty", pixel(target, 0, 0), pixel(target, 1, 0), pixel(target, 2, 0));

            // EN: Aliased source/target with extension and shifted origin.
            // RU: Совпадающие источник и цель при расширении и сдвиге начала.
            filter.leftExtension = 1;
            square.applyFilter(square, square.rect, new Point(1, 0), filter);
            trace("extended alias", pixel(square, 0, 0), pixel(square, 1, 0),
                pixel(square, 0, 1), pixel(square, 1, 1));
        }


        // EN: Read ARGB as exact hexadecimal. / RU: Прочитать ARGB в точном hex.
        private function pixel(bitmap:BitmapData, x:int, y:int):String
        {
            return bitmap.getPixel32(x, y).toString(16);
        }


        // EN: Emit a typed PBJ register declaration.
        // RU: Записать типизированное объявление регистра PBJ.
        private function parameter(b:ByteArray, qualifier:int, channels:int,
            reg:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(qualifier);
            b.writeByte(channels);
            b.writeShort(reg);
            b.writeByte(15 & (15 << (4 - channels)));
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Build one nearest or linear sample from texture index 7.
        // RU: Сформировать ближайшую или линейную выборку текстуры с индексом 7.
        private function program(channels:int, linear:Boolean, transpose:Boolean):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 2, 0, "_OutCoord");
            parameter(b, 2, channels, 1, "output");
            b.writeByte(0xa3);
            b.writeByte(7);
            b.writeByte(channels);
            b.writeUTFBytes("image");
            b.writeByte(0);
            b.writeByte(linear ? 0x31 : 0x30);
            b.writeShort(1);
            b.writeByte((15 & (15 << (4 - channels))) << 4);
            b.writeShort(0);
            b.writeByte(transpose ? 0x40 : 0x10);
            b.writeByte(7);
            return b;
        }
    }
}
