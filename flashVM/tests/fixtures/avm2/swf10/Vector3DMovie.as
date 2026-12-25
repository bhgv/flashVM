// Copyright (c) 2026 bhgv
// EN: Compile a SWF 10 document exercising fractional coordinates and static axes.
// RU: Компилировать документ SWF 10 с дробными координатами и статическими осями.
package
{
    import flash.display.MovieClip;
    import flash.geom.Vector3D;


    // EN: Exercise the public Vector3D API on the first frame.
    // RU: Проверить публичный API Vector3D в первом кадре.
    public class Vector3DMovie extends MovieClip
    {


        // EN: Emit exact, platform-independent results from built-in operations.
        // RU: Вывести точные результаты встроенных операций независимо от платформы.
        public function Vector3DMovie()
        {
            super();
            var a:Vector3D = new Vector3D(-1.5, 2, 0, 2);
            var b:Vector3D = a.clone();
            trace("length", b.lengthSquared, b.length);
            b.project();
            trace("projection", b.x, b.y, b.z, b.w);
            trace("original", a.x, a.y, a.z, a.w);
            var normal:Vector3D = Vector3D.X_AXIS.crossProduct(Vector3D.Y_AXIS);
            trace("normal", normal.x, normal.y, normal.z, normal.w);
            trace("comparison", normal.equals(Vector3D.Z_AXIS), normal.equals(Vector3D.Z_AXIS, true));
            trace("distance", Vector3D.distance(a, b), a.dotProduct(b));
            var axes:Vector.<Vector3D> = new Vector.<Vector3D>(1);
            trace("default", axes[0] === null);
            axes[0] = normal;
            axes.push(a, b);
            var pair:Vector.<Vector3D> = axes.slice(1);
            trace("typed", pair is Vector.<Vector3D>, pair.length, pair[0] === a, axes[0].z);
            trace("search", axes.indexOf(a), axes.indexOf(new Object()), axes.lastIndexOf(a));
            try
            {
                axes[0] = new Object();
            }
            catch (e:TypeError)
            {
                trace("coercion", e.errorID, axes[0] === normal);
            }
            b.scaleBy(-2);
            b.incrementBy(a);
            trace("cancel", b.x, b.y, b.z, b.w);
        }
    }
}
