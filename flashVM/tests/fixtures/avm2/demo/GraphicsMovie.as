// Copyright (c) 2026 bhgv
// EN: Draw a Flash 9 scene and verify the AS3 display list before host pixel checks.
// RU: Нарисовать сцену Flash 9 и проверить список отображения перед сверкой пикселей.
package demo
{
    import flash.display.DisplayObject;
    import flash.display.DisplayObjectContainer;
    import flash.display.GradientType;
    import flash.display.Graphics;
    import flash.display.InterpolationMethod;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.display.SpreadMethod;
    import flash.geom.Matrix;

    public class GraphicsMovie extends MovieClip
    {
        // EN: Build overlapping layers with native geometry.
        // RU: Построить слои с перекрытием и нативной геометрией.
        public function GraphicsMovie()
        {
            graphics.beginFill(0xaa0000);
            graphics.drawRect(2, 2, 18, 18);
            graphics.endFill();

            var clip:MovieClip = new MovieClip();
            clip.name = "overlay";
            clip.x = 6;
            clip.y = 5;
            clip.scaleX = 2;
            clip.scaleY = 1;
            clip.graphics.beginFill(0x0000cc);
            clip.graphics.drawRect(0, 0, 4, 8);
            clip.graphics.endFill();
            addChild(clip);

            var group:Sprite = new Sprite();
            group.x = 24;
            group.y = 2;
            var circle:Shape = new Shape();
            circle.name = "circle";
            var pen:Graphics = circle.graphics;
            pen.beginFill(0x009900);
            var draw:Function = pen.drawCircle;
            draw(8, 8, 6);
            pen.endFill();
            group.addChild(circle);
            var round:Shape = new Shape();
            round.x = 16;
            round.graphics.beginFill(0xcc7700);
            round.graphics.drawRoundRect(0, 0, 16, 14, 12);
            round.graphics.endFill();
            group.addChild(round);
            addChild(group);
            trace("types", this is MovieClip, clip is Sprite, group is DisplayObjectContainer,
                !(group is MovieClip), circle is DisplayObject, !(circle is Sprite),
                pen is Graphics, circle.graphics === pen);
            trace("list", numChildren, group.numChildren, getChildAt(0) === clip,
                getChildAt(1) === group, getChildByName("overlay") === clip,
                group.getChildByName("circle") === circle, group.getChildIndex(round), contains(circle),
                circle.parent === group, clip.scaleX, clip.alpha, Math.round(circle.width));

            var old:Shape = new Shape();
            old.x = 2;
            old.y = 29;
            old.graphics.beginFill(0xff00ff);
            old.graphics.drawRect(0, 0, 10, 10);
            addChild(old);
            trace("remove", removeChildAt(2) === old, old.parent === null, numChildren, !contains(old));

            var hidden:Shape = new Shape();
            hidden.x = 24;
            hidden.y = 28;
            hidden.graphics.beginFill(0xcc00cc);
            hidden.graphics.drawRect(0, 0, 10, 10);
            hidden.visible = false;
            addChild(hidden);

            var wedge:Shape = new Shape();
            wedge.graphics.beginFill(0x00cccc, 0.5);
            wedge.graphics.drawEllipse(41, 28, 12, 10);
            wedge.graphics.endFill();
            wedge.graphics.lineStyle(2, 0x660066, 1, false, "normal", "square", "bevel");
            wedge.graphics.moveTo(6, 43);
            wedge.graphics.curveTo(15, 43, 24, 43);
            wedge.graphics.lineStyle();
            wedge.graphics.moveTo(26, 43);
            wedge.graphics.lineTo(31, 43);
            addChild(wedge);

            var cleared:Shape = new Shape();
            cleared.graphics.beginFill(0xff00ff);
            cleared.graphics.drawRect(55, 24, 8, 8);
            cleared.graphics.clear();
            addChild(cleared);
            trace("styles", !hidden.visible, cleared.width == 0, numChildren);
            try
            {
                getChildAt(12);
            }
            catch (index:RangeError)
            {
                trace("bounds", index.errorID);
            }
            try
            {
                pen.drawRect(999999, 0, 10, 4);
            }
            catch (size:ArgumentError)
            {
                trace("coordinate", size.errorID, Math.round(circle.width));
            }
            verifyMatrix();
            drawGradients();
        }


        // EN: Check typed fields, method extraction, post-concatenation and closure identity.
        // RU: Проверить типы полей, извлечение метода, порядок умножения и копирование.
        private function verifyMatrix():void
        {
            var m:Matrix = new Matrix(2);
            var clone:Function = m.clone;
            var copy:Object = clone();
            m.createBox(2, 3, 0, 5, 7);
            m.translate(2, 1);
            m.scale(2, 3);
            m.concat(m);
            var key:String = "tx";
            var dynamicMatrix:* = m;
            dynamicMatrix[key] = "3";
            var rotation:Function = dynamicMatrix["rotate"];
            rotation(Math.PI / 2);
            trace("matrix", copy is Matrix, (copy as Matrix) !== m, copy.a, copy.d,
                Math.round(m.a), Math.round(m.b), Math.round(m.c), Math.round(m.d),
                Math.round(m.tx), Math.round(dynamicMatrix["ty"]), "ty" in m);
        }


        // EN: Snapshot a gradient, reject malformed replacements and render the original paint.
        // RU: Скопировать градиент, отклонить неверные замены и вывести исходный стиль.
        private function padGradient(pen:Graphics):void
        {
            var m:Matrix = new Matrix();
            m.createGradientBox(16, 8, 0, 6, 50);
            var colors:Array = [0xff0000, 0x0000ff];
            var alphas:Array = [1, 1];
            var ratios:Array = [0, 255];
            var fill:Function = pen.beginGradientFill;
            fill(GradientType.LINEAR, colors, alphas, ratios, m, SpreadMethod.PAD, InterpolationMethod.RGB);
            colors[0] = 0x00ff00;
            alphas[1] = 0;
            ratios[0] = 255;
            m.identity();
            try
            {
                pen.beginGradientFill(GradientType.LINEAR, colors, [1], ratios, m);
            }
            catch (length:ArgumentError)
            {
                trace("gradient length", length.errorID);
            }
            try
            {
                pen.beginGradientFill(GradientType.LINEAR, colors, [1, 1], [255, 0], m);
            }
            catch (order:ArgumentError)
            {
                trace("gradient order", order.errorID);
            }
            try
            {
                pen.beginGradientFill(GradientType.LINEAR, colors, [1, 1], [0, 255], new Matrix(0, 0, 0, 0));
            }
            catch (matrix:ArgumentError)
            {
                trace("gradient singular", matrix.errorID);
            }
            pen.drawRect(2, 50, 24, 8);
            pen.endFill();
        }


        // EN: Add reflect, repeat, focal, linear-light and default styles for pixel checks.
        // RU: Нарисовать отражённый, повторяющийся, фокусный и линейный градиенты для сверки.
        private function drawGradients():void
        {
            var shape:Shape = new Shape();
            var pen:Graphics = shape.graphics;
            padGradient(pen);
            var blackWhite:Array = [0, 0xffffff];
            var opaque:Array = [1, 1];
            var endpoints:Array = [0, 255];
            var m:Matrix = new Matrix();
            m.createGradientBox(8, 8, 0, 34, 50);
            pen.beginGradientFill(GradientType.LINEAR, blackWhite, opaque, endpoints, m, SpreadMethod.REFLECT);
            pen.drawRect(28, 50, 24, 8);
            pen.endFill();

            m.createGradientBox(20, 20, 0, 54, 46);
            pen.beginGradientFill(GradientType.RADIAL, [0xffffff, 0x00ff00], opaque, endpoints, m,
                SpreadMethod.PAD, InterpolationMethod.LINEAR_RGB, 0.3);
            pen.drawCircle(64, 56, 10);
            pen.endFill();

            m.createGradientBox(8, 4, 0, 6, 67);
            pen.lineStyle(4);
            pen.lineGradientStyle(GradientType.LINEAR, blackWhite, opaque, endpoints, m, SpreadMethod.REPEAT);
            pen.moveTo(2, 69);
            pen.lineTo(26, 69);
            pen.lineStyle();
            pen.lineGradientStyle(GradientType.LINEAR, blackWhite, opaque, endpoints, m);
            pen.moveTo(30, 69);
            pen.lineTo(47, 69);

            m.createGradientBox(16, 8, 0, 4, 80);
            pen.beginGradientFill(GradientType.LINEAR, blackWhite, opaque, endpoints, m,
                SpreadMethod.PAD, InterpolationMethod.LINEAR_RGB);
            pen.drawRect(4, 80, 16, 8);
            pen.endFill();
            pen.beginGradientFill(GradientType.LINEAR, [0x88aa33], [1], [0]);
            pen.drawRect(24, 80, 12, 8);
            pen.endFill();
            addChild(shape);
            var types:Object = GradientType;
            var spread:Object = SpreadMethod;
            var interpolation:Object = InterpolationMethod;
            var repeat:String = "REPEAT";
            trace("gradient", types.RADIAL, spread[repeat], interpolation.RGB);
        }
    }
}
