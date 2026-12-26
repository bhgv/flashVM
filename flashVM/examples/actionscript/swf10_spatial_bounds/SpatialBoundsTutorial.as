/* Copyright (c) 2026 bhgv
 * EN: Compare local and stage bounds before and after projection.
 * RU: Сравнить локальные границы и границы сцены до и после проекции.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Rectangle;

    public class SpatialBoundsTutorial extends MovieClip
    {
        public function SpatialBoundsTutorial()
        {
            super();
            var panel:MovieClip = new MovieClip();
            addChild(panel);
            panel.graphics.beginFill(0x224466);
            panel.graphics.drawRect(0, 0, 100, 100);
            panel.graphics.endFill();
            panel.x = 220;
            panel.y = 270;
            printBox("flat", panel.getRect(stage));

            // EN: Set the camera and move the panel away by one focal length.
            // RU: Задать камеру и удалить панель на одно фокусное расстояние.
            panel.z = 250;
            panel.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = panel.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(100, 150);
            printBox("stage", panel.getRect(stage));
            printBox("local", panel.getRect(panel));
            trace("bounds-hit", panel.hitTestPoint(180, 230, false), panel.hitTestPoint(240, 300, false));

            // EN: Clear the spatial transform and repeat the query.
            // RU: Сбросить пространственное преобразование и повторить запрос.
            panel.transform.matrix = new Matrix(1, 0, 0, 1, 220, 270);
            printBox("reset", panel.getRect(stage));
        }

        // EN: Round for a readable trace. / RU: Округлить для читаемой трассы.
        private function printBox(name:String, box:Rectangle):void
        {
            trace(name, Math.round(box.x * 1000) / 1000, Math.round(box.y * 1000) / 1000,
                Math.round(box.width * 1000) / 1000, Math.round(box.height * 1000) / 1000);
        }
    }
}
