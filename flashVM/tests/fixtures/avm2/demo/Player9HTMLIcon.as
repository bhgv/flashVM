/* Copyright (c) 2026 bhgv
 * EN: Provide an authored display class for named HTML image lookup.
 * RU: Предоставить авторский класс сцены для поиска именованного изображения HTML.
 */
package demo
{
    import flash.display.Sprite;

    public final class Player9HTMLIcon extends Sprite
    {
        /* EN: Make a visible two-dimensional object with no external assets.
         * RU: Создать видимый двухмерный объект без внешних ресурсов. */
        public function Player9HTMLIcon()
        {
            graphics.beginFill(0x24B877);
            graphics.drawRect(0, 0, 12, 9);
            graphics.endFill();
        }
    }
}
