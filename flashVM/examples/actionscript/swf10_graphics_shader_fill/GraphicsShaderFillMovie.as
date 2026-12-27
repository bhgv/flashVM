/* Copyright (c) 2026 bhgv
 * EN: Exercise retained finite affine Shader fills and strokes in BitmapData.draw.
 * RU: Проверить удерживаемые аффинные Shader-заливки и обводки в BitmapData.draw.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.GraphicsEndFill;
    import flash.display.GraphicsPath;
    import flash.display.GraphicsShaderFill;
    import flash.display.GraphicsStroke;
    import flash.display.IGraphicsData;
    import flash.display.IGraphicsFill;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.Shape;
    import flash.geom.Matrix;
    import flash.events.Event;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class GraphicsShaderFillMovie extends MovieClip
    {
        private var saved:Shape; // EN: Retained across GC. / RU: Удерживается через GC.
        private var frames:int = 0; // EN: Count owner ticks. / RU: Считать такты владельца.

        // EN: Compare direct pen and batch drawing, and distinguish snapshot
        // fields from the descriptor's live Shader/Matrix references.
        // RU: Сравнить прямое перо и пакет, отличить снимок полей
        // от живых ссылок Shader/Matrix дескриптора.
        public function GraphicsShaderFillMovie()
        {
            var empty:GraphicsShaderFill = new GraphicsShaderFill();
            trace("default", empty.shader == null, empty.matrix == null,
                  empty is IGraphicsData, empty is IGraphicsFill);

            var shader:Shader = new Shader(program(4));
            shader.data.blue.value = [0.25];
            var matrix:Matrix = new Matrix(0, 4, 4, 0, 0, 0);
            var shape:Shape = new Shape();
            var target:BitmapData = new BitmapData(6, 6, true, 0);

            // EN: X and Y are exchanged by the inverse matrix.
            // Subsequent mutations must not change the retained values.
            // RU: Обратная матрица меняет X и Y местами.
            // Последующие изменения не меняют сохранённые значения.
            shape.graphics.beginShaderFill(shader, matrix);
            matrix.identity();
            shader.data.blue.value = [0.5];
            shape.graphics.drawRect(0, 0, 4, 4);
            shape.graphics.endFill();
            target.draw(shape);
            trace("transpose", pixel(target, 1, 0), pixel(target, 0, 1), pixel(target, 4, 4));
            target = new BitmapData(8, 8, true, 0);
            target.draw(shape, new Matrix(2, 0, 0, 2, 0, 0));
            trace("world", pixel(target, 2, 0), pixel(target, 0, 2));

            var identity:Matrix = new Matrix(4, 0, 0, 4, 0, 0);
            var descriptor:GraphicsShaderFill = new GraphicsShaderFill(shader, identity);
            empty.shader = shader;
            empty.matrix = identity;
            trace("references", descriptor.shader === shader, descriptor.matrix === identity,
                  empty.shader === shader, empty.matrix === identity);

            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(1, 1);
            path.lineTo(3, 1);
            path.lineTo(3, 3);
            path.lineTo(1, 3);
            path.lineTo(1, 1);
            var records:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            records.push(descriptor, path, new GraphicsEndFill());
            shape.graphics.clear();
            shape.graphics.drawGraphicsData(records);
            shader.data.blue.value = [1];
            identity.identity();
            target = new BitmapData(6, 6, true, 0);
            target.draw(shape);
            trace("batch", pixel(target, 1, 1), pixel(target, 2, 1), pixel(target, 0, 0));

            // EN: A singular matrix fails before replacing the active paint.
            // RU: Вырожденная матрица отклоняется до замены активного стиля.
            shape.graphics.clear();
            shape.graphics.beginShaderFill(shader, new Matrix(4, 0, 0, 4, 0, 0));
            try
            {
                shape.graphics.beginShaderFill(shader, new Matrix(0, 0, 0, 0, 0, 0));
                trace("unexpected singular");
            }
            catch (badMatrix:ArgumentError)
            {
                trace("singular", badMatrix.errorID);
            }
            try
            {
                shape.graphics.beginShaderFill(new Shader(program(1)));
                trace("unexpected channels");
            }
            catch (badChannels:ArgumentError)
            {
                trace("channels blocked", badChannels.errorID);
            }
            shape.graphics.drawRect(0, 0, 4, 4);
            shape.graphics.endFill();
            target = new BitmapData(6, 6, true, 0);
            target.draw(shape);
            trace("retained", pixel(target, 1, 1));

            // EN: Explicit UVT is not a shader coordinate matrix: reject it
            // before publishing any geometry, and keep the previous paths.
            // RU: Явные UVT не являются матрицей Shader: отклонить их
            // до публикации геометрии, сохранив прежние пути.
            shape.graphics.beginShaderFill(shader);
            try
            {
                shape.graphics.drawTriangles(Vector.<Number>([0, 0, 5, 0, 5, 5]), null,
                    Vector.<Number>([0, 0, 1, 0, 1, 1]));
                trace("unexpected UVT");
            }
            catch (uv:ArgumentError)
            {
                trace("UVT blocked", uv.errorID);
            }
            shape.graphics.endFill();
            target = new BitmapData(6, 6, true, 0);
            target.draw(shape);
            trace("UVT rollback", pixel(target, 4, 1), pixel(target, 1, 1));

            shader.data.blue.value = [0.5];
            shape.graphics.clear();
            shape.graphics.lineStyle(2, 0, 1);
            shape.graphics.lineShaderStyle(shader, new Matrix(4, 0, 0, 4, 0, 0));
            shape.graphics.moveTo(1, 2);
            shape.graphics.lineTo(5, 2);
            target = new BitmapData(6, 6, true, 0);
            target.draw(shape);
            trace("stroke", pixel(target, 2, 1), pixel(target, 2, 4));

            // EN: Exercise GraphicsStroke.fill as another IGraphicsFill consumer.
            // RU: Проверить GraphicsStroke.fill как другой потребитель IGraphicsFill.
            var stroke:GraphicsStroke = new GraphicsStroke(2);
            stroke.fill = new GraphicsShaderFill(shader, new Matrix(4, 0, 0, 4, 0, 0));
            path = new GraphicsPath();
            path.moveTo(1, 2);
            path.lineTo(5, 2);
            records = new Vector.<IGraphicsData>();
            records.push(stroke, path);
            shape.graphics.clear();
            shape.graphics.drawGraphicsData(records);
            target = new BitmapData(6, 6, true, 0);
            target.draw(shape);
            trace("batch stroke", pixel(target, 2, 1), pixel(target, 2, 4));

            shape.graphics.clear();
            shape.graphics.beginFill(0x123456);
            shape.graphics.drawRect(0, 0, 2, 2);
            target = new BitmapData(6, 6, true, 0);
            target.draw(shape);
            trace("solid", pixel(target, 1, 1));
            records = new Vector.<IGraphicsData>();
            records.push(new GraphicsShaderFill(shader), path, new GraphicsShaderFill());
            try
            {
                shape.graphics.drawGraphicsData(records);
                trace("unexpected batch");
            }
            catch (badBatch:ArgumentError)
            {
                trace("batch blocked", badBatch.errorID);
            }
            target = new BitmapData(6, 6, true, 0);
            target.draw(shape);
            trace("batch rollback", pixel(target, 1, 1));

            // EN: Missing declared image is rejected before the pen changes.
            // Retain original image identity even after rebinding ShaderInput.
            // RU: Отсутствующий вход отклоняется до смены пера.
            // Исходное изображение удерживается после замены ShaderInput.
            var textured:Shader = new Shader(textureProgram());
            saved = new Shape();
            try
            {
                saved.graphics.beginShaderFill(textured);
                trace("unexpected missing");
            }
            catch (missing:ArgumentError)
            {
                trace("missing", missing.errorID);
            }
            var texture:BitmapData = new BitmapData(2, 2, false, 0xff0000);
            textured.data.image.input = texture;
            saved.graphics.beginShaderFill(textured);
            saved.graphics.drawRect(0, 0, 2, 2);
            saved.graphics.endFill();
            textured.data.image.input = new BitmapData(2, 2, false, 0xff00ff);
            texture.setPixel(1, 0, 0x00ff00);
            target = new BitmapData(4, 4, true, 0);
            target.draw(saved);
            trace("image", pixel(target, 0, 0), pixel(target, 1, 0));
            addEventListener(Event.EXIT_FRAME, afterGC);
        }


        // EN: The test runner collects between owner ticks. Render the retained
        // shader again after original variables and binding descriptors die.
        // RU: Runner собирает мусор между тактами. Снова отрисовать удержанный
        // Shader после освобождения исходных переменных и дескрипторов.
        private function afterGC(event:Event):void
        {
            ++frames;
            if (frames == 2)
            {
                var target:BitmapData = new BitmapData(4, 4, true, 0);
                target.draw(saved);
                trace("gc", pixel(target, 0, 0), pixel(target, 1, 0));
                removeEventListener(Event.EXIT_FRAME, afterGC);
            }
        }


        // EN: Emit a nearest RGBA sample with local pixel coordinates.
        // RU: Записать ближайшую RGBA-выборку в локальных координатах.
        private function textureProgram():ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 2, 0, "_OutCoord");
            parameter(b, 2, 4, 2, "output");
            b.writeByte(0xa3);
            b.writeByte(7);
            b.writeByte(4);
            b.writeUTFBytes("image");
            b.writeByte(0);
            b.writeByte(0x30);
            b.writeShort(2);
            b.writeByte(0xf0);
            b.writeShort(0);
            b.writeByte(0x10);
            b.writeByte(7);
            return b;
        }


        // EN: Inspect a straight-ARGB pixel through the normal raster API.
        // RU: Прочитать пиксель ARGB штатным растровым API.
        private function pixel(bitmap:BitmapData, x:int, y:int):String
        {
            return bitmap.getPixel32(x, y).toString(16);
        }


        // EN: Emit a typed PBJ register declaration in wire order.
        // RU: Записать типизированное объявление в порядке формата PBJ.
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


        // EN: Copy one selected source lane into one destination lane.
        // RU: Копировать выбранный канал источника в канал назначения.
        private function copy(b:ByteArray, lane:int, reg:int, swizzle:int):void
        {
            b.writeByte(0x1d);
            b.writeShort(2);
            b.writeByte(0x80 >> lane);
            b.writeShort(reg);
            b.writeByte(swizzle);
            b.writeByte(0);
        }


        // EN: Build a finite coordinate shader with a blue uniform and alpha 1.
        // A scalar output is valid PBJ but not a graphics colour.
        // RU: Построить конечный координатный Shader с параметром синего и альфой 1.
        // Скалярный выход допустим в PBJ, но не как цвет графики.
        private function program(channels:int):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 2, 0, "_OutCoord");
            parameter(b, 1, 1, 1, "blue");
            parameter(b, 2, channels, 2, "output");
            copy(b, 0, 0, 0);
            if (channels == 4)
            {
                copy(b, 1, 0, 0x40);
                copy(b, 2, 1, 0);
                b.writeByte(0x32);
                b.writeShort(2);
                b.writeByte(0x10);
                b.endian = Endian.BIG_ENDIAN;
                b.writeFloat(1);
                b.endian = Endian.LITTLE_ENDIAN;
            }
            return b;
        }
    }
}
