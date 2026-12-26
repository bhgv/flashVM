/* Copyright (c) 2026 bhgv
 * EN: Compare evenOdd and nonZero on two identical contours.
 * RU: Сравнить evenOdd и nonZero на двух одинаковых контурах.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class GraphicsPathTutorial extends MovieClip
    {
        public function GraphicsPathTutorial()
        {
            super();
            // EN: Outer and inner rectangles, both clockwise.
            // RU: Внешний и внутренний прямоугольники по часовой стрелке.
            var commands:Vector.<int> = Vector.<int>([1, 2, 2, 2, 2, 1, 2, 2, 2, 2]);
            var data:Vector.<Number> = Vector.<Number>([0, 0, 100, 0, 100, 100, 0, 100, 0, 0,
                25, 25, 75, 25, 75, 75, 25, 75, 25, 25]);
            var even:Shape = new Shape();
            var nonzero:Shape = new Shape();
            addChild(even);
            addChild(nonzero);
            nonzero.x = 120;

            // EN: Geometry is copied; different winding gives a hole only on the left.
            // RU: Геометрия копируется; отверстие из-за правила заливки только слева.
            even.graphics.beginFill(0x224466);
            even.graphics.drawPath(commands, data, "evenOdd");
            even.graphics.endFill();
            nonzero.graphics.beginFill(0x224466);
            nonzero.graphics.drawPath(commands, data, "nonZero");
            nonzero.graphics.endFill();
            trace("evenOdd", even.hitTestPoint(10, 10, true), even.hitTestPoint(50, 50, true));
            trace("nonZero", nonzero.hitTestPoint(130, 10, true), nonzero.hitTestPoint(170, 50, true));
        }
    }
}
