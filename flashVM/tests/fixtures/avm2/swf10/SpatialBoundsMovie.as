/* Copyright (c) 2026 bhgv
 * EN: Check projected Stage rectangles, object bounds and independent depths.
 * RU: Проверить пространственные прямоугольники сцены, границы и отдельные глубины.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Rectangle;

    public class SpatialBoundsMovie extends MovieClip
    {
        public function SpatialBoundsMovie()
        {
            super();
            var container:MovieClip = new MovieClip();
            var panel:MovieClip = new MovieClip();
            addChild(container);
            container.addChild(panel);
            panel.x = 220;
            panel.y = 270;
            fill(panel);
            container.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = container.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(100, 150);
            container.z = 250;
            printBox("stage", panel.getBounds(stage));
            printBox("rect", panel.getRect(stage));
            printBox("local", panel.getBounds(panel));
            trace("bounds-hit", panel.hitTestPoint(180, 230), panel.hitTestPoint(240, 300));

            // EN: Compare two independently transformed Stage envelopes.
            // RU: Сравнить две независимо преобразованные области сцены.
            var other:MovieClip = new MovieClip();
            addChild(other);
            fill(other);
            other.x = 170;
            other.y = 220;
            trace("object", panel.hitTestObject(other));
            other.x = 240;
            other.y = 300;
            trace("object-miss", panel.hitTestObject(other));
            removeChild(other);

            // EN: The next local plane has a varying depth across its width.
            // RU: Следующая локальная плоскость меняет глубину вдоль ширины.
            panel.rotationY = 90;
            printBox("tilted", panel.getRect(stage));
            panel.transform.matrix = new Matrix(1, 0, 0, 1, 220, 270);
            panel.scrollRect = new Rectangle(10, 20, 30, 40);
            printBox("viewport", panel.getRect(stage));
            panel.scrollRect = null;
            container.z = -250;
            printBox("hidden", panel.getBounds(stage));
            trace("hidden-hit", panel.hitTestPoint(180, 230));
            container.transform.matrix = new Matrix();
            printBox("flat", panel.getRect(stage));
        }

        // EN: Author a 100-pixel fill. / RU: Задать заливку 100 пикселей.
        private function fill(clip:MovieClip):void
        {
            clip.graphics.beginFill(0x224466);
            clip.graphics.drawRect(0, 0, 100, 100);
            clip.graphics.endFill();
        }

        // EN: Print stable thousandths. / RU: Печатать устойчивые тысячные.
        private function printBox(name:String, box:Rectangle):void
        {
            trace(name, Math.round(box.x * 1000) / 1000, Math.round(box.y * 1000) / 1000,
                Math.round(box.width * 1000) / 1000, Math.round(box.height * 1000) / 1000);
        }
    }
}
