/* Copyright (c) 2026 bhgv
 * EN: Compare the same two Stage pixels before and after projection.
 * RU: Сравнить две одинаковые точки сцены до и после проекции.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Rectangle;

    public class SpatialHitTutorial extends MovieClip
    {
        public function SpatialHitTutorial()
        {
            super();
            var panel:MovieClip = new MovieClip();
            addChild(panel);
            panel.graphics.beginFill(0x224466);
            panel.graphics.drawRect(0, 0, 100, 100);
            panel.graphics.endFill();
            panel.x = 220;
            panel.y = 270;
            trace("flat", panel.hitTestPoint(180, 230, true), panel.hitTestPoint(240, 300, true));

            // EN: Scale the apparent rectangle by moving it away from the camera.
            // RU: Уменьшить видимый прямоугольник удалением от камеры.
            panel.z = 250;
            panel.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = panel.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(100, 150);
            trace("projected", panel.hitTestPoint(180, 230, true), panel.hitTestPoint(240, 300, true));

            // EN: Restrict the query to the projected content viewport.
            // RU: Ограничить запрос пространственной областью содержимого.
            panel.scrollRect = new Rectangle(10, 20, 30, 40);
            trace("viewport", panel.hitTestPoint(165, 215, true), panel.hitTestPoint(176, 215, true));
            panel.scrollRect = null;
            panel.transform.matrix = new Matrix(1, 0, 0, 1, 220, 270);
            trace("reset", panel.hitTestPoint(240, 300, true));
        }
    }
}
