/* Copyright (c) 2026 bhgv
 * EN: Exercise scale9Grid copies, scaled hit geometry and Stage rendering quality.
 * RU: Проверить копии scale9Grid, геометрию попадания и качество отрисовки Stage.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.StageQuality;
    import flash.errors.IllegalOperationError;
    import flash.geom.Point;
    import flash.geom.Rectangle;

    public class ScaleGridMovie extends MovieClip
    {


        /* EN: Check both public name forms, corner preservation and clearing the override.
         * RU: Проверить обе формы публичного имени, сохранение углов и снятие сетки. */
        public function ScaleGridMovie()
        {
            var shape:Shape = new Shape();
            shape.graphics.beginFill(0xff0000);
            shape.graphics.drawRect(0, 0, 10, 10);
            shape.graphics.drawRect(90, 90, 10, 10);
            shape.graphics.endFill();
            addChild(shape);
            shape.scaleX = 2;
            shape.scaleY = 2;
            trace("default|" + (shape.scale9Grid === null) + "|" + shape.hitTestPoint(15, 5, true));

            var supplied:Rectangle = new Rectangle(10, 10, 80, 80);
            shape.scale9Grid = supplied;
            supplied.x = 2;
            var first:Rectangle = shape.scale9Grid;
            first.width = 3;
            var receiver:* = shape;
            var key:String = "scale9Grid";
            var readback:Rectangle = receiver[key];
            trace("copies|" + (readback !== first) + "|" + readback.x + "|" + readback.y + "|" +
                readback.width + "|" + readback.height);
            trace("hit|" + shape.hitTestPoint(5, 5, true) + "|" + shape.hitTestPoint(15, 5, true) +
                "|" + shape.hitTestPoint(195, 195, true));

            var typeError:Boolean = false;
            try
            {
                receiver[key] = new Point(2, 2);
            }
            catch (error:TypeError)
            {
                typeError = error.errorID == 1034;
            }
            trace("type|" + typeError + "|" + (shape.scale9Grid.x == 10));

            var invalid:Boolean = false;
            readback.x = NaN;
            try
            {
                shape.scale9Grid = readback;
            }
            catch (error:ArgumentError)
            {
                invalid = error.errorID == 2004;
            }
            trace("finite|" + invalid + "|" + (shape.scale9Grid.x == 10));

            receiver[key] = null;
            trace("clear|" + (shape.scale9Grid === null) + "|" + shape.hitTestPoint(15, 5, true));

            var stageError:Boolean = false;
            try
            {
                stage.scale9Grid = supplied;
            }
            catch (error:IllegalOperationError)
            {
                stageError = error.errorID == 2071;
            }
            trace("stage|" + (stage.scale9Grid === null) + "|" + stageError);
            checkQuality();
        }


        /* EN: Exercise case conversion and ignored values through the current Stage.
         * RU: Проверить регистр и пропуск недопустимых значений на текущей Stage. */
        private function checkQuality():void
        {
            var initial:String = stage.quality;
            stage.quality = StageQuality.LOW;
            var lower:String = stage.quality;
            stage.quality = "MeDiUm";
            var mixed:String = stage.quality;
            stage.quality = StageQuality.BEST;
            stage.quality = "unknown";
            stage.quality = null;
            trace("quality|" + initial + "|" + lower + "|" + mixed + "|" + stage.quality);
            stage.quality = initial;
        }
    }
}
