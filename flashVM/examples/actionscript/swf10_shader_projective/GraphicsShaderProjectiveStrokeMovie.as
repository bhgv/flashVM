/* Copyright (c) 2026 bhgv
 * EN: Shader variant of the source-only projective stroke oracle.
 * RU: Shader-вариант исходного эталона перспективных обводок.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.display.Shader;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.display.GraphicsShaderFill;
    import flash.display.GraphicsPath;
    import flash.display.GraphicsStroke;
    import flash.display.IGraphicsData;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class GraphicsShaderProjectiveStrokeMovie extends MovieClip
    {
        // EN: Construct a deterministic scene for exact native raster probes; no arguments.
        // RU: Построить воспроизводимую сцену для точных пиксельных проб; без аргументов.
        public function GraphicsShaderProjectiveStrokeMovie()
        {
            super(); // EN: Initialize MovieClip. / RU: Инициализировать MovieClip.
            // EN: Make background opaque so missing pixels and accidental coverage differ.
            // RU: Непрозрачный фон отличает пропуск пикселей от лишнего покрытия.
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            // EN: Same local width gets thinner with depth; square caps project too.
            // RU: Локальная толщина убывает с глубиной; квадратные торцы проецируются.
            var solid:MovieClip = new MovieClip();
            addChild(solid);
            tilt(solid, 24, 30);
            solid.graphics.lineStyle(12, 0xff0000, 1, false, "normal", "square", "round");
            solid.graphics.moveTo(0, 0);
            solid.graphics.lineTo(80, 0);

            var ramp:MovieClip = new MovieClip();
            addChild(ramp);
            tilt(ramp, 24, 80);
            var colors:BitmapData = new BitmapData(2, 1, false, 0xff0000);
            colors.setPixel(1, 0, 0x0000ff);
            ramp.graphics.lineStyle(12, 0, 1, false, "normal", "none");
            ramp.graphics.lineShaderStyle(shaderFromBitmap(colors), new Matrix(40,0,0,20,0,-10));
            ramp.graphics.moveTo(0, 0);
            ramp.graphics.lineTo(80, 0);

            // EN: Retained stroke must pick its Shader descriptor, not a fill.
            // RU: Сохраняемая обводка выбирает свой Shader, не обычную заливку.
            var tex:BitmapData = new BitmapData(2, 1, false, 0x00eeee);
            tex.setPixel(1, 0, 0xee00ee);
            var bitmap:MovieClip = new MovieClip();
            addChild(bitmap);
            tilt(bitmap, 100, 30);
            var style:GraphicsShaderFill = new GraphicsShaderFill(shaderFromBitmap(tex), new Matrix(40,0,0,20,0,-10));
            var stroke:GraphicsStroke = new GraphicsStroke(12, false, "normal", "none", "miter", 3, style);
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(80, 0);
            bitmap.graphics.drawGraphicsData(Vector.<IGraphicsData>([stroke, path]));
            style.shader = null;

            // EN: Area union should apply half alpha once on a self-overlap.
            // RU: В объединении покрытия alpha 0.5 применяется один раз.
            var overlap:MovieClip = new MovieClip();
            addChild(overlap);
            tilt(overlap, 100, 80);
            overlap.graphics.lineStyle(12, 0xff0000, 0.5, false, "normal", "none", "round");
            overlap.graphics.moveTo(0, 0);
            overlap.graphics.lineTo(80, 0);
            overlap.graphics.lineTo(20, 0);

            // EN: The original rectangular coverage crosses the camera plane.
            // RU: Исходное прямоугольное покрытие пересекает плоскость камеры.
            var crossing:MovieClip = new MovieClip();
            addChild(crossing);
            camera(crossing, 250);
            crossing.transform.matrix3D = new Matrix3D(Vector.<Number>([
                250,200,250,0, 0,1,0,0, 0,0,1,0, 20,0,-250,1
            ]));
            crossing.graphics.lineStyle(40, 0, 1, false, "normal", "none");
            crossing.graphics.lineShaderStyle(shaderFromBitmap(new BitmapData(1,1,false,0xff8800)));
            crossing.graphics.moveTo(-1, 0);
            crossing.graphics.lineTo(4, 0);

            // EN: A hidden stroke must not be visible at its old affine position.
            // RU: Скрытая обводка не должна появляться в старых affine-координатах.
            var hidden:MovieClip = new MovieClip();
            addChild(hidden);
            camera(hidden, 100);
            hidden.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1,0,0,0, 0,1,0,0, 0,0,1,0, 200,50,-150,1
            ]));
            hidden.graphics.lineStyle(20, 0xffffff);
            hidden.graphics.moveTo(0,0);
            hidden.graphics.lineTo(80,0);
            // EN: Screen width is constant even though the centerline is projected.
            // RU: Экранная толщина постоянна при перспективной оси.
            var screen:MovieClip = new MovieClip();
            addChild(screen);
            tilt(screen, 24, 130);
            screen.graphics.lineStyle(12, 0, 1, false, "none", "none");
            screen.graphics.lineShaderStyle(shaderFromBitmap(new BitmapData(1,1,false,0x00ff00)));
            screen.graphics.moveTo(0,0);
            screen.graphics.lineTo(80,0);

            // EN: A hidden hairline must not leak into its old affine position.
            // RU: Скрытая hairline не должна появиться в прежней affine-позиции.
            hidden.graphics.lineStyle(0, 0xffffff);
            hidden.graphics.moveTo(0,20);
            hidden.graphics.lineTo(80,20);
            // EN: A visible hairline covers one Stage pixel for hit testing.
            // RU: Видимая hairline при hit test покрывает один пиксель сцены.
            var hair:MovieClip = new MovieClip();
            addChild(hair);
            tilt(hair, 170, 110);
            hair.graphics.lineStyle(0, 0, 1, false, "normal", "none");
            hair.graphics.lineShaderStyle(shaderFromBitmap(new BitmapData(1,1,false,0xffffff)));
            hair.graphics.moveTo(0,0);
            hair.graphics.lineTo(80,0);
            trace("screen hits|" + screen.hitTestPoint(64,134,true) + "|" +
                screen.hitTestPoint(64,138,true) + "|" + hair.hitTestPoint(180,110.2,true) +
                "|" + hair.hitTestPoint(180,110.8,true) + "|" + hidden.hitTestPoint(220,70,true));
            trace("projective stroke ready");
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


        // EN: Attach camera to clip; focal is positive length in Stage pixels.
        // RU: Прикрепить камеру к clip; focal — положительный фокус в пикселях Stage.
        private function camera(clip:MovieClip, focal:Number):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = clip.transform.perspectiveProjection;
            p.focalLength = focal;
            p.projectionCenter = new Point(0, 0);
        }

        // EN: Stage coordinates are origin + local/(1+x/100).
        // RU: Координаты сцены равны origin + local/(1+x/100).
        private function tilt(clip:MovieClip, x:Number, y:Number):void
        {
            camera(clip, 100);
            clip.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1 + x/100,y/100,1,0, 0,1,0,0, 0,0,1,0, x,y,0,1
            ]));
        }
    }
}
