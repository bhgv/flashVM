// Copyright (c) 2026 bhgv
// EN: Replay Player 9 geometry factories and Point-based Rectangle methods.
// RU: Проверить фабрики геометрии и операции Rectangle с точками в Player 9.
package demo
{
    import flash.display.Sprite;
    import flash.display.Shape;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.Rectangle;


    public class GeometryMethodsMovie extends Sprite
    {
        // EN: Exercise direct, computed and extracted methods during the first frame.
        // RU: Проверить прямые, вычисляемые и извлечённые методы на первом кадре.
        public function GeometryMethodsMovie()
        {
            var first:Point = new Point(3, 4);
            var second:Point = new Point(6, 8);
            var middle:Point = Point.interpolate(first, second, 0.5);
            var extrapolated:Point = Point.interpolate(first, second, -1);
            trace("distance", Point.distance(first, second), Point.distance(first, first));
            trace("interpolate", middle.x, middle.y, extrapolated.x, extrapolated.y,
                first.x, second.x, middle !== first, middle !== second);
            trace("point", first.toString());

            var factory:* = Point;
            var distance:Function = Point.distance;
            var methodName:String = "polar";
            var heading:Point = factory[methodName](2, Math.PI / 2);
            var polar:Function = factory[methodName];
            var horizontal:Point = polar(7, 0);
            trace("methods", distance.length, polar.length, distance(first, second),
                methodName in factory, Math.abs(heading.x) < 0.00001, heading.y, horizontal.x, horizontal.y);

            var rectangle:Rectangle = new Rectangle(10, 20, 30, 40);
            rectangle.inflatePoint(new Point(2, 3));
            trace("inflate", rectangle.x, rectangle.y, rectangle.width, rectangle.height);
            var offset:Function = rectangle.offsetPoint;
            offset(new Point(1, -2));
            trace("offset", rectangle.x, rectangle.y, rectangle.width, rectangle.height);
            trace("contain", rectangle.containsRect(new Rectangle(10, 16, 5, 6)),
                rectangle.containsRect(new Rectangle(3, 12, 5, 6)));

            try
            {
                var invalid:* = {};
                factory.distance(first, invalid);
            }
            catch (err:TypeError)
            {
                trace("type", err is TypeError);
            }
            try
            {
                rectangle.inflatePoint(null);
            }
            catch (missing:TypeError)
            {
                trace("null", missing is TypeError, rectangle.x, rectangle.width);
            }
            checkMatrix(first);
            corners();
        }

        // EN: Exercise affine coordinates, bound methods and inverse composition.
        // RU: Проверить аффинные координаты, связанные методы и обратное преобразование.
        // EN: Distinguish all four corners and check that clamping keeps the rectangle extent.
        // RU: Различить четыре угла и подтвердить размер прямоугольника при ограничении радиусов.
        private function corners():void
        {
            var shape:Shape = new Shape();
            addChild(shape);
            shape.graphics.beginFill(0x20a050);
            shape.graphics.drawRoundRectComplex(10, 10, 100, 60, 0, 15, 25, 45);
            shape.graphics.endFill();
            trace("corners", shape.width, shape.height, shape.hitTestPoint(11, 11, true),
                shape.hitTestPoint(109, 11, true), shape.hitTestPoint(11, 69, true),
                shape.hitTestPoint(109, 69, true), shape.hitTestPoint(99, 60, true),
                shape.hitTestPoint(20, 59, true), shape.hitTestPoint(50, 40, true));
        }

        private function checkMatrix(first:Point):void
        {
            var matrix:Matrix = new Matrix(2, 1, -1, 3, 10, -5);
            var transform:Function = matrix.transformPoint;
            var mapped:Point = transform(first);
            var delta:Point = matrix.deltaTransformPoint(first);
            trace("matrix", matrix.toString(), transform.length, first.x, first.y, mapped !== first);
            trace("mapped", mapped.x, mapped.y, delta.x, delta.y);
            var inverse:Matrix = matrix.clone();
            inverse.invert();
            var back:Point = inverse.transformPoint(mapped);
            trace("round trip", Math.abs(back.x - first.x) < 0.00001, Math.abs(back.y - first.y) < 0.00001);
            try
            {
                transform(null);
            }
            catch (err:TypeError)
            {
                trace("matrix type", err is TypeError);
            }
        }
    }
}
