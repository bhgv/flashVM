/* Copyright (c) 2026 bhgv
 * EN: Exercise typed button states and menu capture with host pointer input.
 * RU: Проверить типизированные состояния кнопки и захват меню вводом хоста.
 */
package demo {
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.SimpleButton;
    import flash.events.MouseEvent;

    [SWF(width="80",height="16",frameRate="24")]
    public class Player9ButtonMenuMovie extends MovieClip {
        /* EN/RU: Adjacent menu buttons plus a normal button. / Две кнопки меню и обычная. */
        public function Player9ButtonMenuMovie() {
            addButton("A", 4, true);
            addButton("B", 26, true);
            addButton("C", 48, false);
            addMenuClip("D", 10);
            addMenuClip("E", 32);
        }

        /* EN/RU: Separate visible art and offset hit rectangles. / Раздельная графика и область попадания. */
        private function tile(color:uint, left:Number):Shape {
            var shape:Shape = new Shape();
            shape.graphics.beginFill(color);
            shape.graphics.drawRect(left, 0, 7, 8);
            shape.graphics.endFill();
            return shape;
        }

        /* EN/RU: Set each native state through the typed API. / Записать состояния через типизированный API. */
        private function addButton(label:String, left:Number, menu:Boolean):void {
            var button:SimpleButton = new SimpleButton();
            var up:Shape = tile(0xff0000, 0);
            var over:Shape = tile(0x00ff00, 0);
            var down:Shape = tile(0x0000ff, 0);
            var hit:Shape = tile(0xffffff, 8);
            trace(label, button.trackAsMenu, button.enabled, button.hitTestState == null);
            button.name = label;
            button.upState = up;
            button.overState = over;
            button.downState = down;
            button.hitTestState = hit;
            button.trackAsMenu = menu;
            button.enabled = false;
            trace(button.upState === up, button.overState === over, button.downState === down,
                button.hitTestState === hit, button.trackAsMenu, button.enabled);
            button.enabled = true;
            button.x = left;
            button.addEventListener(MouseEvent.MOUSE_DOWN, record);
            button.addEventListener(MouseEvent.MOUSE_UP, record);
            button.addEventListener(MouseEvent.CLICK, record);
            addChild(button);
        }

        /* EN: Exercise MovieClip capture separately from the native SimpleButton states.
         * RU: Проверить захват MovieClip отдельно от нативных состояний SimpleButton. */
        private function addMenuClip(label:String, left:Number):void {
            var clip:MovieClip = new MovieClip();
            clip.name = label;
            clip.x = left;
            clip.y = 10;
            clip.addChild(tile(0xffffff, 0));
            trace(label, clip.trackAsMenu);
            clip.trackAsMenu = true;
            trace(label, clip.trackAsMenu);
            clip.addEventListener(MouseEvent.MOUSE_DOWN, record);
            clip.addEventListener(MouseEvent.MOUSE_UP, record);
            clip.addEventListener(MouseEvent.CLICK, record);
            addChild(clip);
        }

        /* EN/RU: Report the actual typed input target. / Сообщить о фактической цели ввода. */
        private function record(event:MouseEvent):void {
            var button:flash.display.DisplayObject = flash.display.DisplayObject(event.currentTarget);
            trace(button.name, event.type, event.target === button, event.buttonDown);
        }
    }
}
