/* Copyright (c) 2026 bhgv
 * EN: Copy spatial and color state without sharing Matrix3D or camera identity.
 * RU: Копировать пространственные параметры и цвет без общей Matrix3D или камеры.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class SpatialCopyTutorial extends MovieClip
    {
        public function SpatialCopyTutorial()
        {
            super();
            var source:MovieClip = new MovieClip();
            var target:MovieClip = new MovieClip();
            addChild(source);
            addChild(target);

            // EN: Author a 3D pose and the source's local alpha.
            // RU: Задаём пространственную позу и локальную alpha источника.
            source.x = 10;
            source.y = 20;
            source.z = 80;
            source.scaleX = -2;
            source.rotationY = 90;
            source.alpha = 0.5;
            target.z = 100;
            var old:Matrix3D = target.transform.matrix3D;
            target.transform.perspectiveProjection = new PerspectiveProjection();
            target.transform.perspectiveProjection.projectionCenter = new Point(77, 88);

            // EN: Copy, then independently modify source and former target matrix.
            // RU: Копируем, затем отдельно меняем источник и прежнюю матрицу цели.
            target.transform = source.transform;
            var copied:Matrix3D = target.transform.matrix3D;
            trace("copy", copied !== source.transform.matrix3D, copied !== old,
                  target.x, target.y, target.z, target.scaleX, target.rotationY, target.alpha);
            source.z = 160;
            old.appendTranslation(10, 20, 30);
            trace("independent", target.z, target.transform.perspectiveProjection.projectionCenter.x);

            // EN: Copying a flat transform detaches the target's spatial matrix.
            // RU: При копировании 2D-преобразования пространственная матрица цели отвязывается.
            source.transform.matrix = new Matrix(1, 0, 0, 1, 7, 9);
            target.transform = source.transform;
            trace("flat", target.transform.matrix3D == null, target.x, target.y, target.z, target.alpha);
            removeChild(source);
            removeChild(target);
        }
    }
}
