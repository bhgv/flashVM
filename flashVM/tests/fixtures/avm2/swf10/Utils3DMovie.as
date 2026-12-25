// Copyright (c) 2026 bhgv
// EN: Compile projection with a true homogeneous row and separate texture coordinates.
// RU: Скомпилировать проекцию с однородной строкой и отдельными текстурными координатами.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.Utils3D;
    import flash.geom.Vector3D;


    // EN: Exercise both static projection functions on the first frame.
    // RU: Проверить обе статические функции проекции на первом кадре.
    public class Utils3DMovie extends MovieClip
    {


        // EN: Use exactly representable fractions to compare both execution engines.
        // RU: Сравнить оба движка по точно представимым дробным значениям.
        public function Utils3DMovie()
        {
            super();
            var m:Matrix3D = new Matrix3D();
            var raw:Vector.<Number> = m.rawData;
            raw[11] = 1;
            raw[15] = 0;
            m.rawData = raw;
            var input:Vector3D = new Vector3D(3, 5, 2, 17);
            var p:Vector3D = Utils3D.projectVector(m, input);
            trace("projected", p.x, p.y, p.z, p.w);
            trace("source", input.x, input.y, input.z, input.w);
            var xyz:Vector.<Number> = Vector.<Number>([3, 5, 2, 6, 9, 4]);
            var xy:Vector.<Number> = new Vector.<Number>();
            var uvt:Vector.<Number> = Vector.<Number>([0, 0.25, 0, 1, 0.75, 0, 9]);
            Utils3D.projectVectors(m, xyz, xy, uvt);
            trace("screen", xy.join(","));
            trace("texture", uvt.join(","));
            trace("vertices", xyz.join(","));
        }
    }
}
