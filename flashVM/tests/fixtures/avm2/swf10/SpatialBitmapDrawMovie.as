/* Copyright (c) 2026 bhgv
 * EN: Verify BitmapData.draw in the source-root basis with retained 3D children.
 * RU: Проверить BitmapData.draw в базисе источника с пространственными потомками.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;
    import flash.geom.Rectangle;

    public class SpatialBitmapDrawMovie extends MovieClip
    {
        // EN: Draw attached and detached source trees and test opaque destination pixels.
        // RU: Рисовать присоединённое и отсоединённое поддерево и проверять пиксели.
        public function SpatialBitmapDrawMovie()
        {
            super();
            var outer:MovieClip = new MovieClip();
            addChild(outer);
            outer.x = 200;
            camera(outer, 600, 900);

            var source:MovieClip = new MovieClip();
            outer.addChild(source);
            camera(source, 0, 0);
            // EN: The source pose/color/visibility and its ancestors are not drawn.
            // RU: Поза/цвет/видимость источника и внешние предки не рисуются.
            source.transform.matrix3D = new Matrix3D(Vector.<Number>([
                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 80, 90, -250, 1
            ]));
            source.alpha = 0;
            source.visible = false;
            box(source, 0x2266ee, 5, 5);

            var middle:MovieClip = new MovieClip();
            source.addChild(middle);
            middle.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 40, 20, 100, 1
            ]));
            var leaf:MovieClip = new MovieClip();
            middle.addChild(leaf);
            leaf.x = 20;
            leaf.y = 10;
            box(leaf, 0x22aa44, 40, 40);

            var hidden:MovieClip = new MovieClip();
            source.addChild(hidden);
            hidden.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 55, 10, -200, 1
            ]));
            box(hidden, 0xff0000, 20, 20);

            // EN: Project (30, 15)..(50, 35), then apply the caller's 2D matrix.
            // RU: Проекция (30, 15)..(50, 35), затем 2D-матрица вызывающего.
            var result:BitmapData = new BitmapData(160, 80, false, 0x112233);
            var view:Matrix = new Matrix(2, 0, 0, 1, 5, 7);
            result.draw(source, view);
            trace("draw subtree|" + (result.getPixel(10, 9) == 0x2266ee) + "|" +
                (result.getPixel(80, 30) == 0x22aa44) + "|" +
                (result.getPixel(120, 30) == 0x112233) + "|" +
                (result.getPixel(145, 48) == 0x112233));
            var clipped:BitmapData = new BitmapData(160, 80, false, 0x112233);
            clipped.draw(source, view, null, null, new Rectangle(70, 25, 20, 12));
            trace("draw clip|" + (clipped.getPixel(80, 30) == 0x22aa44) + "|" +
                (clipped.getPixel(95, 30) == 0x112233) + "|" +
                (clipped.getPixel(10, 9) == 0x112233));
            outer.removeChild(source);
            var detached:BitmapData = new BitmapData(160, 80,false, 0x112233);
            detached.draw(source, view);
            trace("draw detached|" + (detached.getPixel(80, 30) == result.getPixel(80, 30)) +
                "|" + (detached.getPixel(120, 30) == result.getPixel(120, 30)));

            // EN: Removing a child inside the drawing tree must still remove its paint.
            // RU: Удаление потомка внутри дерева рисования должно исключить его заливку.
            middle.removeChild(leaf);
            var removed:BitmapData = new BitmapData(160, 80, false, 0x112233);
            removed.draw(source, view);
            trace("draw removed|" + (removed.getPixel(80, 30) == 0x112233) +
                "|" + (removed.getPixel(10, 9) == 0x2266ee));
        }

        // EN: Give a clip a copied, explicitly centered camera of focal length 100.
        // RU: Задать клипу камеру с явным центром и фокусом 100.
        private function camera(clip:MovieClip, x:Number, y:Number):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = clip.transform.perspectiveProjection;
            p.focalLength = 100;
            p.projectionCenter = new Point(x, y);
        }

        // EN: Append an opaque local rectangle. / RU: Добавить локальный непрозрачный прямоугольник.
        private function box(clip:MovieClip, color:uint, width:Number, height:Number):void
        {
            clip.graphics.beginFill(color);
            clip.graphics.drawRect(0, 0,width,height);
            clip.graphics.endFill();
        }
    }
}
