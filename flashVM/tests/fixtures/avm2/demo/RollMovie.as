/* Copyright (c) 2026 bhgv
 * EN: Observe non-bubbling roll events while traversing two nested branches.
 * RU: Наблюдать roll-события без всплытия при переходе между двумя вложенными ветвями.
 */
package demo
{
    import flash.display.Sprite;
    import flash.events.MouseEvent;

    public class RollMovie extends Sprite
    {
        /* EN: Make both branches and the adjacent targets inside A.
         * RU: Создать две ветви и соседние цели внутри A. */
        public function RollMovie()
        {
            var a:Sprite = child(this, "A", 4, false);
            child(a, "left", 2, true);
            child(a, "right", 27, true);
            var b:Sprite = child(this, "B", 75, false);
            child(b, "far", 3, true);
        }


        /* EN: Add a named target to owner. Only painted leaves contribute art.
         * RU: Добавить именованную цель в owner. Рисунок есть только у листьев. */
        private function child(owner:Sprite, label:String, x:Number, painted:Boolean):Sprite
        {
            var sprite:Sprite = new Sprite();
            sprite.name = label;
            sprite.x = x;
            if (painted)
            {
                sprite.graphics.beginFill(0x224466);
                sprite.graphics.drawRect(0, 0, 18, 18);
                sprite.graphics.endFill();
            }
            sprite.addEventListener(MouseEvent.ROLL_OVER, record);
            sprite.addEventListener(MouseEvent.ROLL_OUT, record);
            owner.addChild(sprite);
            return sprite;
        }


        /* EN: Compare the target, opposite endpoint and at-target event flags.
         * RU: Сверить цель, противоположный объект и флаги фазы цели. */
        private function record(event:MouseEvent):void
        {
            var related:String = event.relatedObject === stage ? "stage" : event.relatedObject.name;
            trace(event.type + "|" + event.currentTarget.name + "|" + related + "|" +
                (!event.bubbles && !event.cancelable && event.eventPhase == 2 && event.target === event.currentTarget));
        }
    }
}
