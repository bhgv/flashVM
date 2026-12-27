/* Copyright (c) 2026 bhgv
 * EN: Shader paint variant of the source-only projective raster oracle.
 * RU: Shader-вариант исходного эталона перспективного растра.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.display.Shader;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.filters.ColorMatrixFilter;
    import flash.geom.ColorTransform;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class GraphicsShaderProjectivePaintMovie extends MovieClip
    {
        // EN: Construct a deterministic scene for exact native raster probes; no arguments.
        // RU: Построить воспроизводимую сцену для точных пиксельных проб; без аргументов.
        public function GraphicsShaderProjectivePaintMovie()
        {
            super(); // EN: Initialize MovieClip. / RU: Инициализировать MovieClip.
            // EN: Make background opaque so missing pixels and accidental coverage differ.
            // RU: Непрозрачный фон отличает пропуск пикселей от лишнего покрытия.
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            // EN: Transpose and duplicate rows so the non-symmetric matrix
            // below produces the same four local color regions as the oracle.
            // RU: Транспонировать и удвоить строки, чтобы несимметричная
            // матрица сохранила четыре локальные области цветов эталона.
            var tex:BitmapData = new BitmapData(2, 4, false, 0xff0000);
            for (var row:int = 0; row < 4; ++row)
            {
                tex.setPixel(0, row, row < 2 ? 0xff0000 : 0x00ff00);
                tex.setPixel(1, row, row < 2 ? 0x0000ff : 0xffee00);
            }

            // EN: Shader style maps shader coordinates to local pixels.
            // RU: Shader-стиль переводит координаты шейдера в локальные пиксели.
            var square:MovieClip = new MovieClip();
            addChild(square);
            tilt(square, 30, 20);
            square.graphics.beginShaderFill(shaderFromBitmap(tex), new Matrix(0, 40, 20, 0, 0, 0));
            square.graphics.drawPath(Vector.<int>([1,2,2,2,2,1,2,2,2,2]),
                Vector.<Number>([0,0,80,0,80,80,0,80,0,0,8,8,16,8,16,16,8,16,8,8]),
                "evenOdd");
            square.graphics.endFill();

            // EN: A separate mask clips the projected path after sampling.
            // RU: Отдельная маска обрезает проецируемый контур после выборки.
            var maskClip:MovieClip = new MovieClip();
            addChild(maskClip);
            maskClip.graphics.beginFill(0xffffff);
            maskClip.graphics.drawRect(36, 24, 35, 67);
            maskClip.graphics.endFill();
            square.mask = maskClip;

            // EN: Shader's local midpoint is x=40, not the midpoint of the
            // projected screen extent. Hard color stops distinguish the two.
            // RU: Локальная середина шейдера x=40, не середина проекции.
            // Резкая граница цветов различает эти варианты.
            var ramp:MovieClip = new MovieClip();
            addChild(ramp);
            tilt(ramp, 130, 20);
            var colors:BitmapData = new BitmapData(2, 1, false, 0xff0000);
            colors.setPixel(1, 0, 0x0000ff);
            ramp.graphics.beginShaderFill(shaderFromBitmap(colors), new Matrix(40,0,0,80,0,0));
            // EN: Two indexed triangles without UVT keep ordinary local paint coordinates.
            // RU: Два индексированных треугольника без UVT сохраняют локальные координаты.
            ramp.graphics.drawTriangles(Vector.<Number>([0,0,80,0,80,80,0,80]),
                Vector.<int>([0,1,2,0,2,3]));
            ramp.graphics.endFill();
            // EN: Swap red/green in a filtered layer; replay may crop its device origin.
            // RU: Поменять красный/зелёный в слое с фильтром; replay может сдвинуть начало.
            var filter:ColorMatrixFilter = new ColorMatrixFilter([
                0,1,0,0,0, 1,0,0,0,0, 0,0,1,0,0, 0,0,0,1,0
            ]);
            var filters:Array = [filter];
            ramp.filters = filters;
            filters.pop();
            filter.matrix = [1,0,0,0,0, 0,1,0,0,0, 0,0,1,0,0, 0,0,0,1,0];
            trace("filter snapshot " + (ramp.cacheAsBitmap && ramp.filters.length == 1 &&
                ramp.filters[0] !== filter && ramp.filters[0].matrix[1] == 1));

            // EN: Near crossing: orange Shader without UVT, ordinary matrix.
            // RU: Near-пересечение: оранжевый Shader без UVT, обычная матрица.
            var crossing:MovieClip = new MovieClip();
            addChild(crossing);
            camera(crossing);
            crossing.transform.matrix3D = new Matrix3D(Vector.<Number>([
                250,200,250,0, 0,1,0,0, 0,0,1,0, 20,0,-250,1
            ]));
            // EN: Recover the oracle orange through a composed color/alpha offset.
            // RU: Получить оранжевый эталона через смещение цвета и альфы.
            var orange:BitmapData = new BitmapData(1, 1, true, 0x80118800);
            crossing.transform.colorTransform = new ColorTransform(1, 1, 1, 0, 238, 0, 0, 255);
            crossing.graphics.beginShaderFill(shaderFromBitmap(orange));
            crossing.graphics.drawRect(-1, -20, 5, 40);
            crossing.graphics.endFill();

            // EN: Hidden Shader must not appear through a stale 2D transform.
            // RU: Скрытый Shader не должен появиться через старый 2D transform.
            var hidden:MovieClip = new MovieClip();
            addChild(hidden);
            camera(hidden);
            hidden.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1,0,0,0, 0,1,0,0, 0,0,1,0, 200,20,-500,1
            ]));
            // EN: Even a positive alpha offset must not reveal hidden geometry.
            // RU: Даже положительное смещение альфы не проявляет скрытую геометрию.
            hidden.transform.colorTransform = new ColorTransform(1, 1, 1, 0, 0, 0, 0, 255);
            hidden.graphics.beginShaderFill(shaderFromBitmap(new BitmapData(1,1,true,0x00ffffff)));
            hidden.graphics.drawRect(0, 0, 40, 40);
            hidden.graphics.endFill();

            trace("projective paint ready");
        }

        // EN: Build a new Shader and bind the supplied live image.
        // RU: Создать Shader и привязать переданное живое изображение.
        private function shaderFromBitmap(image:BitmapData):Shader
        {
            var shader:Shader = new Shader(textureProgram()); // EN: Parse declarations. / RU: Разобрать объявления.
            shader.data.image.input = image; // EN: Bind live pixels. / RU: Привязать живые пиксели.
            return shader; // EN: Return managed reference. / RU: Вернуть управляемую ссылку.
        }


        // EN: Emit a nearest RGBA sample with local pixel coordinates.
        // RU: Записать ближайшую RGBA-выборку в локальных координатах.
        private function textureProgram():ByteArray
        {
            var b:ByteArray = new ByteArray(); // EN: Fresh PBJ source buffer. / RU: Новый буфер PBJ.
            b.endian = Endian.LITTLE_ENDIAN; // EN: PBJ integers. / RU: Порядок целых PBJ.
            b.writeByte(0xa5); // EN: Version record. / RU: Запись версии.
            b.writeInt(1); // EN: PBJ version 1. / RU: Версия PBJ 1.
            parameter(b, 1, 2, 0, "_OutCoord"); // EN: float2 coordinate input. / RU: Вход float2.
            parameter(b, 2, 4, 2, "output"); // EN: float4 result. / RU: Выход float4.
            b.writeByte(0xa3); // EN: Texture declaration. / RU: Объявление текстуры.
            b.writeByte(7); // EN: Binding index. / RU: Индекс привязки.
            b.writeByte(4); // EN: RGBA arity. / RU: Число каналов RGBA.
            b.writeUTFBytes("image"); // EN: ShaderInput name. / RU: Имя ShaderInput.
            b.writeByte(0); // EN: Name terminator. / RU: Конец имени.
            b.writeByte(0x30); // EN: SAMPLE_NEAREST. / RU: Ближайшая выборка.
            b.writeShort(2); // EN: Destination register. / RU: Регистр выхода.
            b.writeByte(0xf0); // EN: Write all four lanes. / RU: Записать четыре канала.
            b.writeShort(0); // EN: Coordinate register. / RU: Регистр координат.
            b.writeByte(0x10); // EN: XY swizzle. / RU: Выбор компонент XY.
            b.writeByte(7); // EN: Texture index. / RU: Индекс текстуры.
            return b; // EN: Shader owns the parsed program. / RU: Shader владеет разобранной программой.
        }


        // EN: Append a parameter to b: qualifier input/output, float channel count,
        // register index and null-terminated name. No result or ownership transfer.
        // RU: Добавить параметр в b: признак входа/выхода, число float-каналов,
        // номер регистра и имя с нулём. Без результата или передачи владения.
        private function parameter(b:ByteArray, qualifier:int, channels:int,
            reg:int, name:String):void
        {
            b.writeByte(0xa1); // EN: Parameter record. / RU: Запись параметра.
            b.writeByte(qualifier); // EN: Direction. / RU: Направление.
            b.writeByte(channels); // EN: Float type ID. / RU: ID типа float.
            b.writeShort(reg); // EN: Numeric register index. / RU: Номер регистра.
            b.writeByte(15 & (15 << (4 - channels))); // EN: Active lane mask. / RU: Маска компонент.
            b.writeUTFBytes(name); // EN: Reflection name. / RU: Имя для рефлексии.
            b.writeByte(0); // EN: End name. / RU: Конец имени.
        }


        // EN: Fixed focal length and origin. / RU: Фиксированный фокус и начало.
        private function camera(clip:MovieClip):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = clip.transform.perspectiveProjection;
            p.focalLength = 250;
            p.projectionCenter = new Point(0, 0);
        }

        // EN: Preserve the projected offset when depth rises with x.
        // RU: Сохранить смещение проекции при росте глубины с x.
        private function tilt(clip:MovieClip, x:Number, y:Number):void
        {
            camera(clip);
            clip.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1 + x / 100, y / 100, 2.5, 0,
                0, 1, 0, 0, 0, 0, 1, 0, x, y, 0, 1
            ]));
        }
    }
}
