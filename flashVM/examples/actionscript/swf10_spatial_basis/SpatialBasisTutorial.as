// Copyright (c) 2026 bhgv
// EN: Recover a collapsed column and rotate the same live spatial matrix.
// RU: Восстановить вырожденный столбец и повернуть ту же живую матрицу.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;

    public class SpatialBasisTutorial extends MovieClip
    {


        // EN: Use a native child and inspect its local transformation, without GPU.
        // RU: Использовать нативного потомка и проверить его локальную матрицу без GPU.
        public function SpatialBasisTutorial()
        {
            super();
            var clip:MovieClip = new MovieClip();
            addChild(clip);
            clip.x = 10;
            clip.y = 20;
            trace("flat", clip.transform.matrix3D == null, clip.scaleZ);
            clip.scaleZ = 1;
            var live:Matrix3D = clip.transform.matrix3D;
            clip.scaleX = -2;
            clip.scaleX = 0;
            clip.rotationY = 90;
            clip.scaleX = -2;
            clip.z = 30;
            trace("scalars", clip.scaleX, clip.rotationY, clip.z);
            var raw:Vector.<Number> = live.rawData;
            trace("column", Math.round(raw[0]), Math.round(raw[1]), Math.round(raw[2]));
            trace("identity", clip.transform.matrix3D === live);
            clip.transform.matrix3D = null;
            trace("reset", clip.transform.matrix3D == null, clip.scaleZ, clip.rotationY);
            removeChild(clip);
        }
    }
}
