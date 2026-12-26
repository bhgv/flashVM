/* Copyright (c) 2026 bhgv
 * EN: Use two orientations and show local culling with a typed mesh.
 * RU: Две ориентации и локальное отсечение типизированного mesh.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class GraphicsTrianglesTutorial extends MovieClip
    {
        public function GraphicsTrianglesTutorial()
        {
            super();
            // EN: Four corners, two triangles with opposite winding.
            // RU: Четыре угла, два треугольника с противоположным обходом.
            var vertices:Vector.<Number> = Vector.<Number>([0, 0, 80, 0, 0, 80, 80, 80]);
            var indices:Vector.<int> = Vector.<int>([0, 1, 2, 1, 2, 3]);
            var both:Shape = new Shape();
            var culled:Shape = new Shape();
            addChild(both);
            addChild(culled);
            culled.x = 100;
            both.graphics.beginFill(0x337799);
            both.graphics.drawTriangles(vertices, indices);
            both.graphics.endFill();
            culled.graphics.beginFill(0x996633);
            culled.graphics.drawTriangles(vertices, indices, null, "positive");
            culled.graphics.endFill();

            // EN: Retained geometry is independent of the original vectors.
            // RU: Сохраняемая геометрия не зависит от исходных векторов.
            vertices[0] = 1000;
            indices[0] = 3;
            trace("both", both.hitTestPoint(10, 10, true), both.hitTestPoint(70, 70, true));
            trace("culled", culled.hitTestPoint(110, 10, true), culled.hitTestPoint(170, 70, true));
        }
    }
}
