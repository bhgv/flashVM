// Copyright (c) 2026 bhgv
// EN: Check a standalone perspective camera and its Matrix3D projection of actual points.
// RU: Проверить отдельную перспективную камеру и проекцию точек её матрицей Matrix3D.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;
    import flash.geom.Utils3D;
    import flash.geom.Vector3D;


    // EN: Exercise SWF 10 camera parameters from compiler-generated ABC.
    // RU: Проверить параметры камеры SWF 10 из скомпилированного ABC.
    public class ProjectionMovie extends MovieClip
    {


        // EN: Check copied points, invalid setters, matrix ownership and perspective division.
        // RU: Проверить копии точек, отказы записи, владение матрицами и деление на глубину.
        public function ProjectionMovie()
        {
            super();
            var camera:PerspectiveProjection = new PerspectiveProjection();
            var point:Point = camera.projectionCenter;
            trace("default", camera.fieldOfView, camera.focalLength > 480.2455 && camera.focalLength < 480.2456, point.x, point.y);
            point.x = -3.25;
            point.y = 5.5;
            camera.projectionCenter = point;
            point.x = 14;
            var saved:Point = camera.projectionCenter;
            saved.y = 10;
            trace("copied", camera.projectionCenter.x, camera.projectionCenter.y, saved === camera.projectionCenter);
            camera.fieldOfView = 90;
            trace("right angle", camera.focalLength);
            var first:Matrix3D = camera.toMatrix3D();
            trace("first", first.rawData.join(","));
            camera.focalLength = 100;
            var convert:Function = camera.toMatrix3D;
            var second:Matrix3D = convert();
            trace("independent", first.rawData[0], second.rawData[0], first === second);
            var projected:Vector3D = Utils3D.projectVector(second, new Vector3D(1.5, -0.5, 2));
            trace("projected", projected.x, projected.y);
            try
            {
                camera.projectionCenter = null;
            }
            catch (pointError:TypeError)
            {
                trace("null", pointError.errorID, camera.projectionCenter.x);
            }
            try
            {
                camera.fieldOfView = 180;
            }
            catch (angleError:ArgumentError)
            {
                trace("angle", angleError.errorID, camera.focalLength);
            }
            try
            {
                camera.focalLength = 0;
            }
            catch (focusError:ArgumentError)
            {
                trace("focus", focusError.errorID, camera.focalLength);
            }
        }
    }
}
