/* Copyright (c) 2026 bhgv
 * EN: The original 2D Transform assignment has the same result in SWF 9 and 10.
 * RU: Исходное присваивание 2D Transform даёт одинаковый результат в SWF 9 и 10.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.ColorTransform;
    import flash.geom.Matrix;

    public class FlatTransformCopyMovie extends MovieClip
    {
        public function FlatTransformCopyMovie()
        {
            super();
            var source:MovieClip = new MovieClip();
            var target:MovieClip = new MovieClip();
            var child:MovieClip = new MovieClip();
            target.addChild(child);
            source.transform.matrix = new Matrix(1, 2, 3, 4, 5, 6);
            source.transform.colorTransform = new ColorTransform(0.5, 1, 2, 0.75, 4, 5, 6, 7);
            target.transform = source.transform;

            // EN: Round only numeric affine printout; native tests check full precision.
            // RU: Округляем только строки affine; нативные тесты проверяют точность.
            var result:Matrix = target.transform.matrix;
            var color:ColorTransform = target.transform.colorTransform;
            trace("matrix", Math.round(result.a), Math.round(result.b), Math.round(result.c),
                  Math.round(result.d), result.tx, result.ty);
            trace("color", color.redMultiplier, color.blueMultiplier, color.alphaMultiplier,
                  color.redOffset, color.alphaOffset);
            trace("child", target.getChildAt(0) === child);
            source.x = 100;
            source.transform.colorTransform = new ColorTransform();
            trace("independent", target.x, target.transform.colorTransform.redMultiplier);
        }
    }
}
