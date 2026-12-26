/* Copyright (c) 2026 bhgv
 * EN: Whole-Transform assignment copies local spatial and color state,
 * preserving destination identity and its independent camera.
 * RU: Присваивание Transform копирует локальное пространственное состояние
 * и цвет, сохраняя идентичность цели и её отдельную камеру.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.ColorTransform;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;
    import flash.geom.Vector3D;

    public class SpatialTransformCopyMovie extends MovieClip
    {
        public function SpatialTransformCopyMovie()
        {
            super();
            var source:MovieClip = new MovieClip();
            var destination:MovieClip = new MovieClip();
            var child:MovieClip = new MovieClip();
            addChild(source);
            addChild(destination);
            destination.addChild(child);

            // EN: Author source pose and signed scales; create separate cameras.
            // RU: Задаём позу и знаковые масштабы источника; камеры раздельны.
            source.x = 5;
            source.y = 6;
            source.z = 75;
            source.scaleX = -2;
            source.scaleY = 3;
            source.rotationY = 90;
            source.transform.colorTransform = new ColorTransform(0.5, 1, 2, 0.75, 4, 5, 6, 7);
            source.transform.perspectiveProjection = new PerspectiveProjection();
            source.transform.perspectiveProjection.projectionCenter = new Point(11, 12);
            destination.transform.perspectiveProjection = new PerspectiveProjection();
            destination.transform.perspectiveProjection.projectionCenter = new Point(20, 30);
            destination.z = 99;
            var old:Matrix3D = destination.transform.matrix3D;
            var original:Matrix3D = source.transform.matrix3D;
            destination.transform = source.transform;
            var copied:Matrix3D = destination.transform.matrix3D;

            // EN: The matrix copy is independent, and child identity is retained.
            // RU: Копия матрицы независима, идентичность потомка сохранена.
            trace("copy", copied !== original, copied !== old,
                  destination.x, destination.y, destination.z,
                  destination.scaleX, destination.scaleY, destination.rotationY,
                  destination.getChildAt(0) === child);
            var color:ColorTransform = destination.transform.colorTransform;
            trace("color", color.redMultiplier, color.blueMultiplier, color.alphaMultiplier,
                  color.redOffset, color.alphaOffset);
            trace("camera separate", destination.transform.perspectiveProjection.projectionCenter.x,
                  source.transform.perspectiveProjection.projectionCenter.x);
            original.position = new Vector3D(100, 200, 300);
            old.position = new Vector3D(400, 500, 600);
            trace("independent", destination.x, destination.y, destination.z);
            destination.transform = destination.transform;
            trace("self", destination.transform.matrix3D === copied);

            // EN: Copy from affine-only source: detach the spatial destination.
            // RU: Копируем 2D-источник: пространственная матрица цели отвязывается.
            source.transform.matrix = new Matrix(2, 1, 3, 4, 10, 20);
            destination.transform = source.transform;
            trace("flat", destination.transform.matrix3D == null,
                  destination.transform.matrix.a, destination.transform.matrix.b,
                  destination.transform.matrix.c, destination.transform.matrix.d,
                  destination.x, destination.y, destination.z);
            copied.position = new Vector3D(-1, -2, -3);
            trace("old detached", destination.x, destination.y, destination.z,
                  destination.transform.perspectiveProjection.projectionCenter.x);
        }
    }
}
