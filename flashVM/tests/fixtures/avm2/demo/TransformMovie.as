// Copyright (c) 2026 bhgv
// EN: Check attached 2D transforms, copied values and parent composition.
// RU: Проверить трансформации 2D узлов сцены, копии значений и композицию с предком.
package demo
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.geom.ColorTransform;
    import flash.geom.Matrix;
    import flash.geom.Rectangle;
    import flash.geom.Transform;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;

    public class TransformMovie extends MovieClip
    {
        // EN: Apply matrix and color changes through live wrappers and compare snapshots.
        // RU: Применить матрицу и цвет через живые обёртки и сравнить снимки значений.
        public function TransformMovie()
        {
            var group:Sprite = new Sprite();
            var child:Shape = new Shape();
            child.graphics.beginFill(0x204080);
            child.graphics.drawRect(0, 0, 10, 8);
            child.graphics.endFill();
            addChild(group);
            group.addChild(child);
            group.transform.matrix = new Matrix(2, 0, 0, 3, 100, 50);
            group.transform.colorTransform = new ColorTransform(2, 1, 1, 0.5, 3);

            var transform:Transform = new Transform(child);
            trace("type|" + getQualifiedClassName(transform) + "|" + (transform !== child.transform) +
                "|" + (getDefinitionByName("flash.geom.Transform") === Transform));
            var local:Matrix = new Matrix(1, 0.5, -0.5, 1, 7, 9);
            var key:String = "matrix";
            transform[key] = local;
            local.tx = 99;
            transform.matrix.tx = 88;
            trace("local|" + transform.matrix.tx + "|" + child.x + "|" + child.y +
                "|" + (key in transform) + "|" + (transform[key] is Matrix));

            var matrix:Matrix = child.transform.concatenatedMatrix;
            trace("world|" + matrix.a + "|" + matrix.b + "|" + matrix.c + "|" + matrix.d +
                "|" + matrix.tx + "|" + matrix.ty);
            var bounds:Rectangle = transform.pixelBounds;
            trace("bounds|" + bounds.x + "|" + bounds.y + "|" + bounds.width + "|" + bounds.height);

            var color:ColorTransform = new ColorTransform(3, 1, 1, 0.5, 4);
            transform.colorTransform = color;
            color.redOffset = 50;
            var combined:ColorTransform = child.transform.concatenatedColorTransform;
            trace("color|" + transform.colorTransform.redOffset + "|" + combined.redMultiplier +
                "|" + combined.redOffset + "|" + combined.alphaMultiplier);

            var copy:Shape = new Shape();
            copy.transform = transform;
            child.x += 2;
            trace("copy|" + copy.transform.matrix.tx + "|" + copy.transform.matrix.b +
                "|" + copy.transform.colorTransform.redOffset + "|" + transform.matrix.tx);
            try
            {
                transform.matrix = null;
            }
            catch (error:TypeError)
            {
                trace("null|" + error.errorID);
            }
        }
    }
}
