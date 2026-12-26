/* Copyright (c) 2026 bhgv
 * EN: Check projected fill, normal stroke, masks, viewports and descendants.
 * RU: Проверить пространственные заливки, обводки, маски, области и потомков.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Rectangle;

    public class SpatialShapeMovie extends MovieClip
    {
        public function SpatialShapeMovie()
        {
            super();
            var container:MovieClip = new MovieClip();
            var panel:MovieClip = new MovieClip();
            addChild(container);
            container.addChild(panel);
            panel.x = 220;
            panel.y = 270;
            fill(panel, 100, 100);
            setCamera(container);
            container.z = 250;

            // EN: Projected rectangle [160,210] x [210,260], not the original XY box.
            // RU: Проекция [160,210] x [210,260], а не исходный XY-прямоугольник.
            trace("fill", panel.hitTestPoint(180, 230, true), panel.hitTestPoint(240, 300, true),
                panel.hitTestPoint(159, 230, true), hitTestPoint(180, 230, true));
            // EN: The bounds-only route remains the old affine query.
            // RU: Запрос только границ пока остаётся прежним affine-запросом.
            trace("bounds-deferred", panel.hitTestPoint(240, 300, false),
                panel.hitTestPoint(180, 230, false));
            var query:Function = panel.hitTestPoint;
            trace("closure", query(180, 230, true));

            // EN: Check the half-open viewport after inverse projection.
            // RU: Проверить полуоткрытую область после обратной проекции.
            panel.scrollRect = new Rectangle(10, 20, 30, 40);
            trace("viewport", panel.hitTestPoint(165, 215, true), panel.hitTestPoint(176, 215, true),
                panel.hitTestPoint(170, 230, true));
            panel.scrollRect = null;

            // EN: A script mask is sampled in its own spatial plane.
            // RU: Маска скрипта проверяется в собственной пространственной плоскости.
            var maskClip:MovieClip = new MovieClip();
            container.addChild(maskClip);
            maskClip.x = 220;
            maskClip.y = 270;
            fill(maskClip, 20, 100);
            panel.mask = maskClip;
            trace("mask", panel.hitTestPoint(165, 230, true), panel.hitTestPoint(180, 230, true),
                maskClip.hitTestPoint(165, 230, true));
            // EN: Move the mask to a different depth while keeping its projected
            // origin fixed; its projected width changes from 10 to 6.667.
            // RU: Перенести маску на другую глубину, сохранив начало проекции;
            // её видимая ширина меняется с 10 на 6.667.
            maskClip.x = 280;
            maskClip.y = 330;
            maskClip.z = 250;
            trace("mask-depth", panel.hitTestPoint(165, 230, true), panel.hitTestPoint(169, 230, true));
            panel.mask = null;
            container.removeChild(maskClip);

            // EN: A differently tilted panel uses its own inverse ray.
            // RU: Наклонённая панель использует свой обратный луч.
            panel.rotationY = 90;
            trace("tilt", panel.hitTestPoint(165.217, 236.957, true),
                panel.hitTestPoint(240, 300, true));

            // EN: Ordinary positive-width strokes share the local plane.
            // RU: Обычные обводки положительной толщины лежат в локальной плоскости.
            panel.transform.matrix = new Matrix(1, 0, 0, 1, 220, 270);
            panel.graphics.clear();
            panel.graphics.lineStyle(4, 0);
            panel.graphics.moveTo(0, 0);
            panel.graphics.lineTo(100, 0);
            trace("stroke", panel.hitTestPoint(180, 210.5, true),
                panel.hitTestPoint(180, 212, true));
            container.z = -250;
            trace("eye", panel.hitTestPoint(180, 210, true));

            // EN: The affine path and matrix identity survive clearing the spatial pose.
            // RU: После удаления 3D-позы сохраняется affine-путь и отсутствие Matrix3D.
            container.transform.matrix = new Matrix();
            panel.graphics.clear();
            fill(panel, 100, 100);
            trace("flat", panel.hitTestPoint(240, 300, true), panel.hitTestPoint(180, 230, true),
                panel.transform.matrix3D == null, container.transform.matrix3D == null);
            trace("invalid", panel.hitTestPoint(NaN, 300, true));

            // EN: Parent is edge-on through the eye, child is again face-on.
            // RU: Предок виден с ребра через глаз, а потомок снова обращён к сцене.
            var edge:MovieClip = new MovieClip();
            var front:MovieClip = new MovieClip();
            addChild(edge);
            edge.addChild(front);
            edge.x = 100;
            edge.y = 150;
            edge.z = 250;
            edge.rotationY = 90;
            front.rotationY = -90;
            fill(edge, 100, 100);
            fill(front, 100, 100);
            setCamera(edge);
            trace("descendant", edge.hitTestPoint(125, 175, true), front.hitTestPoint(125, 175, true));
        }

        // EN: Attach an independent 250-pixel camera to the container.
        // RU: Привязать независимую камеру с фокусом 250 пикселей к контейнеру.
        private function setCamera(clip:MovieClip):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = clip.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(100, 150);
        }

        // EN: Author a closed filled rectangle.
        // RU: Задать замкнутый прямоугольник с заливкой.
        private function fill(clip:MovieClip, w:Number, h:Number):void
        {
            clip.graphics.beginFill(0x224466);
            clip.graphics.drawRect(0, 0, w, h);
            clip.graphics.endFill();
        }
    }
}
