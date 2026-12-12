/* Copyright (c) 2026 bhgv
 * EN: Draw live BitmapData via Bitmap, Graphics and a transformed bitmap draw.
 * RU: Рисовать живой BitmapData через Bitmap, Graphics и draw с матрицей.
 */
package demo
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.PixelSnapping;
    import flash.display.Shape;
    import flash.errors.EOFError;
    import flash.events.Event;
    import flash.geom.ColorTransform;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.Rectangle;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public class BitmapsMovie extends MovieClip
    {
        private var texture:BitmapData; /* Mutable pixels shared by the two displays. */
        private var view:Bitmap;        /* Display acquiring a new texture on frame three. */
        private var replacement:BitmapData; /* Independent replacement with opaque blue pixels. */
        private var frame:int;          /* Number of received ENTER_FRAME events. */

        /* EN: Exercise typed pixel operations and install both display paths.
         * RU: Проверить типизированные операции над пикселями и создать два варианта отрисовки. */
        public function BitmapsMovie()
        {
            texture = new BitmapData(4, 3, true, 0xff112233);
            var area:Rectangle = texture.rect;
            trace("rect|" + area.width + "|" + area.height + "|" + (area.containsPoint(new Point(1, 1))));
            texture.setPixel32(1, 1, 0x80607080);
            texture.setPixel(1, 1, 0xa0b0c0);
            trace("alpha|" + (texture.getPixel32(1, 1) === uint(0x80a0b0c0) && texture.getPixel(9, 9) === 0));
            var copy:BitmapData = texture.clone();
            copy.fillRect(new Rectangle(0, 0, 2, 1), 0xffaa2200);
            texture.copyPixels(copy, new Rectangle(0, 0, 2, 1), new Point(0, 1));
            trace("copy|" + (texture.getPixel(0, 1) === 0xaa2200 && texture.getPixel(0, 0) === 0x112233));
            checkRegions(copy);
            checkPixelBytes(copy);
            checkCompare();
            checkHitTest();
            checkColorTransform();
            var target:BitmapData = new BitmapData(8, 6, false, 0xff000000);
            target.draw(copy, new Matrix(1, 0, 0, 1, 3, 1));
            trace("draw|" + (target.getPixel32(3, 1) === uint(0xffaa2200) && target.getPixel(2, 1) === 0));
            target.dispose();
            try
            {
                target.getPixel(0, 0);
            }
            catch (e:ArgumentError)
            {
                trace("disposed|" + e.errorID);
            }

            view = new Bitmap(texture, PixelSnapping.NEVER, false);
            view.x = 4;
            view.y = 6;
            addChild(view);
            var tile:Shape = new Shape();
            tile.graphics.beginBitmapFill(texture, new Matrix(1, 0, 0, 1, 12, 4));
            tile.graphics.drawRect(12, 4, 4, 3);
            tile.graphics.endFill();
            addChild(tile);
            var world:Point = view.localToGlobal(new Point(1, 1));
            var local:Point = view.globalToLocal(world);
            var bounds:Rectangle = view.getBounds(stage);
            trace("view|" + (view.bitmapData === texture) + "|" + view.pixelSnapping +
                "|" + world.x + "|" + world.y + "|" + local.x + "|" + bounds.x + "|" + bounds.width);
            trace("hit|" + view.hitTestPoint(5, 7, true) + "|" + view.hitTestObject(tile));
            replacement = new BitmapData(2, 2, false, 0xff0000ff);
            addEventListener(Event.ENTER_FRAME, update);
        }


        /* EN: Check both kinds of pixel differences, equal pixels and dimension codes.
         * RU: Сверить оба вида различий пикселей, равные пиксели и коды размеров. */
        private function checkCompare():void
        {
            var left:BitmapData = new BitmapData(3, 1, true, 0xff000000);
            var right:BitmapData = left.clone();
            var compare:Function = left.compare;
            trace("compareSize|" + compare(left) + "|" + compare(right) + "|" +
                compare(new BitmapData(2, 2)) + "|" + compare(new BitmapData(3, 2)));
            left.setPixel32(0, 0, 0xff203010);
            right.setPixel32(0, 0, 0xff305008);
            left.setPixel32(1, 0, 0x80000000);
            right.setPixel32(1, 0, 0xc0000000);
            var diff:BitmapData = compare(right) as BitmapData;
            trace("comparePixels|" + diff.transparent + "|" +
                (diff.getPixel32(0, 0) === uint(0xfff0e008)) + "|" +
                (diff.getPixel32(1, 0) === uint(0xc0ffffff)) + "|" +
                (diff.getPixel32(2, 0) === 0) + "|" +
                (left.getPixel32(0, 0) === uint(0xff203010)));
            try
            {
                compare(null);
            }
            catch (e:TypeError)
            {
                trace("compareNull|" + e.errorID);
            }
            right.dispose();
            try
            {
                compare(right);
            }
            catch (invalid:ArgumentError)
            {
                trace("compareDisposed|" + invalid.errorID);
            }
        }


        /* EN: Check translated point, rectangle and bitmap overlap at alpha boundaries.
         * RU: Сверить точку, прямоугольник и растры со сдвигом на границах альфа-порога. */
        private function checkHitTest():void
        {
            var a:BitmapData = new BitmapData(3, 2, true, 0);
            var b:BitmapData = new BitmapData(2, 1, true, 0);
            a.setPixel32(1, 0, 0x80000000);
            b.setPixel32(0, 0, 0xff000000);
            var origin:Point = new Point(-3, 5);
            var hit:Function = a.hitTest;
            trace("hitPoint|" + hit(origin, 128, new Point(-2, 5)) + "|" +
                !hit(origin, 129, new Point(-2, 5)) + "|" +
                !hit(origin, 0, new Point(-3, 5)) + "|" +
                !hit(origin, 1, new Point(2147483647, 5)));
            trace("hitBox|" + hit(origin, 128, new Rectangle(-7, 5, 6, 1)) + "|" +
                !hit(origin, 1, new Rectangle(-4, 5, 2, 1)) + "|" +
                hit(origin, 0, new Rectangle(-3, 6, 1, 1)) + "|" +
                !hit(origin, 1, new Rectangle(-2, 5, -1, 2)));
            trace("hitBitmap|" + hit(origin, 128, b, new Point(-2, 5), 500) + "|" +
                !hit(origin, 128, b, new Point(-3, 5)) + "|" +
                hit(origin, 128, new Bitmap(b), new Point(-2, 5)));
            try
            {
                hit(origin, 1, {});
            }
            catch (e:TypeError)
            {
                trace("hitKind|" + e.errorID);
            }
            a.dispose();
            trace("hitDisposed|" + !hit(origin, 0, origin));
        }


        /* EN: Verify typed color state, channel saturation and clipped bitmap edits.
         * RU: Сверить типизированный цвет, насыщение каналов и обрезку области растра. */
        private function checkColorTransform():void
        {
            var channels:ColorTransform = new ColorTransform(2, 3, 0.5, 0.5, 7, 11, 13, 17);
            var concat:Function = channels.concat;
            concat(new ColorTransform(3, 5, 4, 2, 3, 5, 8, 1));
            trace("colorConcat|" + (channels.redMultiplier === 6 && channels.greenMultiplier === 15 &&
                channels.blueMultiplier === 2 && channels.alphaMultiplier === 1 && channels.redOffset === 13 &&
                channels.greenOffset === 26 && channels.blueOffset === 17 && channels.alphaOffset === 17.5));
            var colorKey:String = "color";
            channels[colorKey] = 0xff123456;
            trace("colorPacked|" + (channels is ColorTransform && channels[colorKey] === uint(0x123456) &&
                channels.redMultiplier === 0 && channels.greenMultiplier === 0 && channels.blueMultiplier === 0 &&
                channels.alphaMultiplier === 1 && channels.alphaOffset === 17.5));

            var patch:BitmapData = new BitmapData(4, 2, true, 0xff204080);
            patch.setPixel32(0, 0, 0);
            var paint:Function = patch.colorTransform;
            paint(new Rectangle(0.5, 0.5, 2, 1), new ColorTransform(2, 0.5, 1, 1, 7, -3, 255, 10));
            trace("colorRegion|" + (patch.getPixel32(0, 0) === 0 &&
                patch.getPixel32(0, 1) === uint(0xff471dff) && patch.getPixel32(1, 0) === uint(0xff471dff) &&
                patch.getPixel32(2, 1) === uint(0xff204080)));
            var alpha:BitmapData = new BitmapData(1, 1, true, 0x40102030);
            alpha.colorTransform(alpha.rect, new ColorTransform(1, 1, 1, 2));
            var preserved:Boolean = alpha.getPixel32(0, 0) >>> 24 === 64;
            alpha.colorTransform(alpha.rect, new ColorTransform(2, 1, 1, 2));
            var opaque:BitmapData = new BitmapData(1, 1, false, 0xff102030);
            opaque.colorTransform(opaque.rect, new ColorTransform(2, 1, 1, 0));
            trace("colorAlpha|" + (preserved && alpha.getPixel32(0, 0) >>> 24 === 128 &&
                opaque.getPixel32(0, 0) === uint(0xff202030)));
        }


        /* EN: Exercise clipping, ARGB order and short input starting at a nonzero cursor.
         * RU: Проверить обрезку, порядок ARGB и короткий ввод из ненулевой позиции. */
        private function checkPixelBytes(source:BitmapData):void
        {
            var read:Function = source.getPixels;
            var bytes:ByteArray = read(new Rectangle(-1, 0, 3, 2));
            var atEnd:Boolean = bytes.position === 16 && bytes.length === 16 && bytes.endian === Endian.BIG_ENDIAN;
            bytes.position = 0;
            trace("pixelBytes|" + atEnd + "|" + (bytes.readUnsignedInt() === uint(0xffaa2200)) + "|" +
                (source.getPixels(new Rectangle(9, 9, 1, 1)).length === 0));
            var input:ByteArray = new ByteArray();
            input.endian = Endian.LITTLE_ENDIAN;
            input.writeByte(0);
            input.writeUnsignedInt(0x11223344);
            input.writeByte(0x55);
            input.position = 1;
            var target:BitmapData = new BitmapData(2, 1, false, 0xff121212);
            try
            {
                target.setPixels(new Rectangle(-1, 0, 3, 1), input);
            }
            catch (e:EOFError)
            {
                trace("pixelEof|" + e.errorID + "|" + input.position + "|" +
                    (target.getPixel32(0, 0) === uint(0xff223344) &&
                     target.getPixel32(1, 0) === uint(0xff121212) && input.bytesAvailable === 1));
            }
        }


        /* EN: Exercise bounded color queries and pixel writes using the independent source bitmap.
         * RU: Проверить цветовые области и запись пикселей с независимым источником source. */
        private function checkRegions(source:BitmapData):void
        {
            var red:Rectangle = source.getColorBoundsRect(0xffffff, 0xaa2200);
            var target:BitmapData = new BitmapData(4, 3, false, 0);
            var origin:Point = new Point();
            var changed:uint = target.threshold(source, source.rect, origin, "==", 0xaa2200, 0xff006633, 0xffffff);
            trace("threshold|" + red.x + "|" + red.y + "|" + red.width + "|" + red.height +
                "|" + changed + "|" + (target.getPixel(1, 0) === 0x006633 && target.getPixel(2, 0) === 0));
            target.merge(source, source.rect, origin, 256, 0, 0, 0);
            trace("merge|" + (target.getPixel(1, 0) === 0xaa6633 && target.getPixel(2, 0) === 0x110000));
            target.noise(19, 42, 42, 7, true);
            trace("noise|" + (target.getPixel32(2, 1) === uint(0xff2a2a2a)));
        }

        /* EN: Change a shared pixel, then switch only the Bitmap display to a new source.
         * RU: Изменить общий пиксель, затем сменить источник только у Bitmap. */
        private function update(e:Event):void
        {
            ++frame;
            if (frame === 2)
            {
                var bytes:ByteArray = new ByteArray();
                bytes.writeUnsignedInt(0xffee5566);
                bytes.position = 0;
                texture.setPixels(new Rectangle(0, 0, 1, 1), bytes);
                trace("changed");
            }
            else if (frame === 3)
            {
                view.bitmapData = replacement;
                view.smoothing = true;
                trace("replaced|" + (view.bitmapData === replacement && view.smoothing));
            }
        }
    }
}
