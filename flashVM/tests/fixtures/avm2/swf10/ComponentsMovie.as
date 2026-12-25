// Copyright (c) 2026 bhgv
// EN: Recover a signed fractional transform in the three orientation styles.
// RU: Восстановить дробное преобразование со знаком в трёх стилях ориентации.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.Orientation3D;
    import flash.geom.Vector3D;


    // EN: Compile and execute typed geometry calls with the independent ASC harness.
    // RU: Скомпилировать и выполнить типизированные вызовы геометрии с независимым ASC.
    public class ComponentsMovie extends MovieClip
    {


        // EN: Compare round trips, component ownership and malformed arguments.
        // RU: Проверить обратные преобразования, владение компонентами и неверные аргументы.
        public function ComponentsMovie()
        {
            super();
            var source:Matrix3D = new Matrix3D();
            source.appendScale(2, 3, -4);
            source.appendRotation(90, Vector3D.Z_AXIS);
            source.appendTranslation(-2.5, 2.25, -3.5);
            var styles:Array = [Orientation3D.EULER_ANGLES, Orientation3D.AXIS_ANGLE, Orientation3D.QUATERNION];
            for each (var style:String in styles)
            {
                var parts:Vector.<Vector3D> = source.decompose(style);
                var result:Matrix3D = new Matrix3D();
                trace(style, parts.length, parts[0].x, parts[2].z, result.recompose(parts, style),
                    result.determinant, result.transformVector(new Vector3D(0, 1, 0)).x);
                parts[0].x = 17;
                trace("copy", source.position.x, result.position.x);
            }
            var empty:Vector.<Vector3D> = new Vector.<Vector3D>(3);
            trace("missing", source.recompose(empty), source.determinant);
            try
            {
                source.decompose("not a style");
            }
            catch (err:Error)
            {
                trace("style error", err.errorID);
            }
            var values:Vector.<Vector3D> = source.decompose();
            values[2].x = 0;
            trace("collapse", source.recompose(values), source.determinant);
            values[2].x = 2;
            trace("recover", source.recompose(values), source.determinant);
        }
    }
}
