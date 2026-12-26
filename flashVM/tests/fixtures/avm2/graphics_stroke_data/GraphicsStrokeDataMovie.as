/* Copyright (c) 2026 bhgv
 * EN: Real SWF comparing retained and ordinary solid, gradient and bitmap strokes.
 * RU: Реальный SWF для сравнения сохраняемых и обычных solid, gradient и bitmap обводок.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.BitmapData;
    import flash.display.GraphicsBitmapFill;
    import flash.display.GraphicsGradientFill;
    import flash.display.GraphicsSolidFill;
    import flash.display.GraphicsStroke;
    import flash.display.GraphicsPath;
    import flash.display.IGraphicsData;
    import flash.display.IGraphicsFill;
    import flash.display.IGraphicsStroke;
    import flash.geom.Matrix;

    public class GraphicsStrokeDataMovie extends MovieClip
    {
        public function GraphicsStrokeDataMovie()
        {
            super();
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            var blank:GraphicsStroke = new GraphicsStroke(NaN);
            trace("defaults", isNaN(blank.thickness), blank.pixelHinting, blank.scaleMode,
                blank.caps, blank.joints, blank.miterLimit, blank.fill === null);
            trace("markers", blank is IGraphicsStroke, blank is IGraphicsData,
                blank is IGraphicsFill, blank.constructor === GraphicsStroke);
            var solid:GraphicsSolidFill = new GraphicsSolidFill(0xff0000);
            var stroke:GraphicsStroke = new GraphicsStroke(10, false, "normal",
                "none", "miter", 4, solid);
            var typed:Vector.<IGraphicsStroke> = new Vector.<IGraphicsStroke>();
            typed.push(stroke);
            trace("identity", stroke.fill === solid, typed[0] === stroke,
                stroke.constructor === GraphicsStroke);

            var a:Shape = new Shape();
            var b:Shape = new Shape();
            addChild(a);
            addChild(b);
            var list:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            var path:GraphicsPath = new GraphicsPath();

            // EN: Original paths keep the thickness/color chosen at drawing.
            // RU: Старые пути сохраняют толщину и цвет, выбранные при рисовании.
            path.moveTo(20, 20);
            path.lineTo(100, 20);
            list.push(stroke, path);
            a.graphics.drawGraphicsData(list);
            b.graphics.lineStyle(10, 0xff0000, 1, false, "normal", "none", "miter", 4);
            b.graphics.moveTo(20, 40);
            b.graphics.lineTo(100, 40);
            stroke.thickness = 12;
            solid.color = 0xff00ff;
            stroke.pixelHinting = true;
            stroke.scaleMode = "none";
            stroke.caps = "square";
            stroke.joints = "bevel";
            stroke.miterLimit = 5;
            trace("edits", stroke.thickness, stroke.pixelHinting, stroke.scaleMode,
                stroke.caps, stroke.joints, stroke.miterLimit, stroke.constructor === GraphicsStroke);

            var matrix:Matrix = new Matrix();
            matrix.createGradientBox(80, 40, 0, 20, 50);
            var ramp:GraphicsGradientFill = new GraphicsGradientFill("linear",
                [0xee0000, 0xee0000, 0x0000ee, 0x0000ee], [1, 1, 1, 1],
                [0, 127, 127, 255], matrix);
            stroke.fill = ramp;
            stroke.thickness = 10;
            stroke.pixelHinting = false;
            stroke.scaleMode = "normal";
            stroke.caps = "none";
            path.commands.length = 0;
            path.data.length = 0;
            path.moveTo(20, 70);
            path.lineTo(100, 70);
            a.graphics.drawGraphicsData(list);
            b.graphics.lineStyle(10, 0, 1, false, "normal", "none", "bevel");
            b.graphics.lineGradientStyle("linear", ramp.colors, ramp.alphas, ramp.ratios, matrix);
            b.graphics.moveTo(20, 100);
            b.graphics.lineTo(100, 100);

            // EN: Both bitmap paints retain live pixels, not the source style object.
            // RU: Обе bitmap-обводки сохраняют живые пиксели, не исходную запись.
            var image:BitmapData = new BitmapData(2, 2, false, 0xff00cc);
            var paint:GraphicsBitmapFill = new GraphicsBitmapFill(image, null, true, false);
            stroke.fill = paint;
            path.commands.length = 0;
            path.data.length = 0;
            path.moveTo(20, 130);
            path.lineTo(100, 130);
            a.graphics.drawGraphicsData(list);
            b.graphics.lineBitmapStyle(image);
            b.graphics.moveTo(20, 180);
            b.graphics.lineTo(100, 180);
            image.setPixel(0, 0, 0x00ee00);
            image.setPixel(1, 0, 0x00ee00);
            image.setPixel(0, 1, 0x00ee00);
            image.setPixel(1, 1, 0x00ee00);
            paint.bitmapData = null;
            trace("bitmap identity", stroke.fill === paint, paint.bitmapData === null);

            // EN: Replace bitmap by gradient in one pen and by solid in the other.
            // RU: Заменить bitmap градиентом в одном пере и цветом в другом.
            a.graphics.lineGradientStyle("linear", ramp.colors, ramp.alphas, ramp.ratios, matrix);
            a.graphics.moveTo(20, 155);
            a.graphics.lineTo(100, 155);
            b.graphics.lineStyle(10, 0xcc00cc, 1, false, "normal", "none");
            b.graphics.moveTo(20, 205);
            b.graphics.lineTo(100, 205);

            // EN: Invalid nested fill after valid geometry must roll back the whole list.
            // RU: Неверная вложенная заливка после геометрии откатывает весь список.
            path.commands.length = 0;
            path.data.length = 0;
            path.moveTo(140, 50);
            path.lineTo(200, 50);
            stroke.fill = solid;
            var bad:GraphicsStroke = new GraphicsStroke(10);
            bad.fill = new GraphicsGradientFill();
            list.push(bad);
            try
            {
                a.graphics.drawGraphicsData(list);
            }
            catch (e:ArgumentError)
            {
                trace("rollback error", e.errorID);
            }
            trace("rollback", a.hitTestPoint(170, 50, true));
            list.pop();
            try
            {
                stroke.caps = "invalid";
            }
            catch (e:ArgumentError)
            {
                trace("selector", e.errorID, stroke.caps);
            }
            list[0] = blank;
            path.commands.length = 0;
            path.data.length = 0;
            path.moveTo(20, 225);
            path.lineTo(100, 225);
            a.graphics.drawGraphicsData(list);
            trace("disabled", a.hitTestPoint(40, 225, true));
        }
    }
}
