/* Copyright (c) 2026 bhgv
 * EN: Draw using named constants instead of numeric or string literals.
 * RU: Рисовать с именованными константами вместо численных и строковых литералов.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.GraphicsPathCommand;
    import flash.display.GraphicsPathWinding;
    import flash.display.TriangleCulling;
    import flash.utils.getDefinitionByName;

    public class GraphicsOptionsTutorial extends MovieClip
    {
        public function GraphicsOptionsTutorial()
        {
            super();
            // EN: Use a class token dynamically, then read the native constants.
            // RU: Получить токен класса динамически, затем читать нативные константы.
            var commands:Object = getDefinitionByName("flash.display::GraphicsPathCommand");
            var winding:Object = GraphicsPathWinding;
            var culling:Object = TriangleCulling;
            trace("same class", commands === GraphicsPathCommand);

            var left:Shape = new Shape();
            var right:Shape = new Shape();
            right.x = 50;
            addChild(left);
            addChild(right);
            left.graphics.beginFill(0x337799);
            left.graphics.drawPath(Vector.<int>([commands.MOVE_TO, commands.LINE_TO, commands.LINE_TO,
                commands.LINE_TO]), Vector.<Number>([0, 0, 40, 0, 0, 40, 0, 0]), winding.NON_ZERO);
            left.graphics.endFill();

            // EN: The right-hand triangle survives because only negative area is culled.
            // RU: Правый треугольник остаётся, так как отсекается лишь отрицательная площадь.
            right.graphics.beginFill(0x996633);
            right.graphics.drawTriangles(Vector.<Number>([0, 0, 40, 0, 0, 40]),
                null, null, culling.NEGATIVE);
            right.graphics.endFill();
            trace("inside", left.hitTestPoint(5, 5, true), right.hitTestPoint(55, 5, true));
        }
    }
}
