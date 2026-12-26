/* Copyright (c) 2026 bhgv
 * EN: Project and recover a point on a child clip's local plane.
 * RU: Спроецировать и восстановить точку на локальной плоскости потомка.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Point;
    import flash.geom.Vector3D;
    import flash.geom.PerspectiveProjection;

    public class SpatialPointTutorial extends MovieClip
    {
        public function SpatialPointTutorial()
        {
            super();
            var container:MovieClip = new MovieClip();
            var panel:MovieClip = new MovieClip();
            addChild(container);
            container.addChild(panel);

            // EN: A translated parent places its child's flat plane in 3D.
            // RU: Перенос родителя размещает 2D-плоскость потомка в 3D.
            container.z = 250;
            panel.x = 220;
            panel.y = 270;
            container.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = container.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(100, 150);

            // EN: Convert between the local plane and stage pixels.
            // RU: Преобразуем координаты между локальной плоскостью и сценой.
            var screen:Point = panel.localToGlobal(new Point(40, -20));
            var local:Vector3D = panel.globalToLocal3D(screen);
            trace("screen", Math.round(screen.x), Math.round(screen.y));
            trace("local", Math.round(local.x), Math.round(local.y), local.z);

            // EN: An arbitrary 3D point can have a different depth.
            // RU: Произвольная 3D-точка может иметь другую глубину.
            screen = panel.local3DToGlobal(new Vector3D(0, 0, 250));
            trace("deeper", Math.round(screen.x), Math.round(screen.y));
            removeChild(container);
        }
    }
}
