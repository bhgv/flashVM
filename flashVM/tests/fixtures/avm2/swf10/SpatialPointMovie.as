/* Copyright (c) 2026 bhgv
 * EN: Exercise the projected coordinate queries independently of raster output.
 * RU: Проверить пространственные запросы координат независимо от растрового вывода.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Rectangle;
    import flash.geom.Vector3D;

    public class SpatialPointMovie extends MovieClip
    {
        public function SpatialPointMovie()
        {
            super();
            var container:MovieClip = new MovieClip();
            var panel:MovieClip = new MovieClip();
            addChild(container);
            container.addChild(panel);
            panel.x = 220;
            panel.y = 270;
            container.z = 250;

            // EN: Set attached focal length directly; independent of SWF dimensions.
            // RU: Задаём фокус привязанной камеры независимо от размеров SWF.
            container.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = container.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(100, 150);
            var input:Point = new Point(40, -20);
            var pixel:Point = panel.localToGlobal(input);
            var local:Point = panel.globalToLocal(pixel);
            var local3d:Vector3D = panel.globalToLocal3D(pixel);
            trace("project", rounded(pixel.x), rounded(pixel.y), pixel !== input);
            trace("inverse", rounded(local.x), rounded(local.y), local !== pixel);
            trace("inverse3d", rounded(local3d.x), rounded(local3d.y), local3d.z, local3d.w);
            trace("unchanged", input.x, input.y, panel.transform.matrix3D == null);

            // EN: All three coordinates matter; user w is not a position weight.
            // RU: Учитываются три компоненты; пользовательское w не вес позиции.
            var vector:Vector3D = new Vector3D(0, 0, 250, 12);
            pixel = panel.local3DToGlobal(vector);
            trace("depth", rounded(pixel.x), rounded(pixel.y), vector.w);
            var closed:Function = panel.local3DToGlobal;
            pixel = closed(vector);
            trace("closure", closed.length, rounded(pixel.x), rounded(pixel.y));

            // EN: The viewport origin is subtracted in local coordinates.
            // RU: Начало viewport вычитается в локальных координатах.
            panel.scrollRect = new Rectangle(10, 20, 100, 100);
            pixel = panel.localToGlobal(input);
            local = panel.globalToLocal(pixel);
            trace("viewport", rounded(pixel.x), rounded(pixel.y), rounded(local.x), rounded(local.y));
            panel.scrollRect = null;

            // EN: Rotate the local plane; the inverse follows its actual orientation.
            // RU: Повернуть локальную плоскость; обратный луч учитывает наклон.
            panel.rotationY = 90;
            pixel = panel.localToGlobal(new Point(40, 0));
            local = panel.globalToLocal(pixel);
            trace("tilted", rounded(pixel.x), rounded(pixel.y), rounded(local.x), rounded(local.y));
            panel.transform.matrix = new Matrix(1, 0, 0, 1, 220, 270);

            // EN: An authored child camera overrides the nearest ancestor.
            // RU: Заданная камера потомка заменяет ближайшую камеру предка.
            panel.transform.perspectiveProjection = camera;
            panel.transform.perspectiveProjection.projectionCenter = new Point(200, 300);
            pixel = panel.localToGlobal(new Point());
            trace("override", rounded(pixel.x), rounded(pixel.y));
            panel.transform.perspectiveProjection = null;
            pixel = panel.localToGlobal(new Point());
            trace("inherit", rounded(pixel.x), rounded(pixel.y));

            // EN: No finite projection at the camera eye; inverse has no intersection.
            // RU: В глазу камеры нет конечной проекции; обратный луч не пересекается.
            container.z = -250;
            pixel = panel.localToGlobal(new Point());
            local = panel.globalToLocal(new Point(120, 160));
            trace("eye", isNaN(pixel.x), isNaN(pixel.y), isNaN(local.x), isNaN(local.y));
            container.z = 250;
            container.scaleX = 0;
            local = panel.globalToLocal(new Point(120, 160));
            trace("collapsed", isNaN(local.x), isNaN(local.y));

            // EN: The original 2D route must remain exact and not promote display objects.
            // RU: Исходный 2D-путь сохраняет точность и не переводит объекты в 3D.
            container.transform.matrix = new Matrix();
            pixel = panel.localToGlobal(input);
            local3d = panel.globalToLocal3D(pixel);
            trace("flat", pixel.x, pixel.y, local3d.x, local3d.y, local3d.z,
                panel.transform.matrix3D == null, container.transform.matrix3D == null);
            pixel = panel.local3DToGlobal(new Vector3D(0, 0, 250));
            trace("flat-depth", rounded(pixel.x), rounded(pixel.y), panel.transform.matrix3D == null);
            try
            {
                panel.globalToLocal3D(null);
            }
            catch (e:TypeError)
            {
                trace("null", e.errorID);
            }
            var dynamicPanel:Object = panel;
            try
            {
                dynamicPanel.local3DToGlobal(new Point());
            }
            catch (e:TypeError)
            {
                trace("type", e.errorID);
            }
            try
            {
                dynamicPanel.local3DToGlobal();
            }
            catch (e:ArgumentError)
            {
                trace("arity", e.errorID);
            }
        }

        // EN: Print stable thousandths while checking a nontrivial numeric answer.
        // RU: Печатать устойчивые тысячные, проверяя нетривиальное число.
        private function rounded(value:Number):Number
        {
            return Math.round(value * 1000) / 1000;
        }
    }
}
