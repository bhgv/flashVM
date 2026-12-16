// Copyright (c) 2026 bhgv
// EN: Exercise direct Stage siblings, reordering, reparenting and masked paint.
// RU: Проверить прямых потомков Stage, их порядок, перенос и маскирование.
package
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.display.Stage;
    import flash.errors.IllegalOperationError;
    import flash.events.Event;

    public class StageDirectChildren extends MovieClip
    {
        public function StageDirectChildren()
        {
            var scene:Stage = stage;
            trace("initial", scene.numChildren, scene.getChildAt(0) === this, parent === scene);
            paint(this, 0x0000ff, 0, 0, 24, 24);
            var colored:Sprite = new Sprite();
            colored.name = "colored";
            paint(colored, 0xff0000, 0, 0, 24, 24);
            colored.addEventListener(Event.ADDED_TO_STAGE, report);
            colored.addEventListener(Event.REMOVED_FROM_STAGE, report);
            scene.addChildAt(colored, 0);
            trace("below", scene.getChildIndex(colored), scene.getChildByName("colored") === colored);
            scene.swapChildren(this, colored);
            trace("above", scene.getChildIndex(colored), scene.contains(colored), contains(colored));
            addChild(colored);
            trace("reparented", colored.parent === this, colored.stage === scene, scene.numChildren);
            scene.addChild(colored);
            trace("returned", colored.parent === scene, scene.removeChildAt(1) === colored, colored.stage === null);
            scene.addChild(colored);
            var maskClip:Sprite = new Sprite();
            paint(maskClip, 0xffffff, 4, 6, 12, 12);
            scene.addChild(maskClip);
            colored.mask = maskClip;
            trace("final", scene.numChildren, scene.getChildAt(1) === colored, scene.getChildAt(2) === maskClip);
            scene.removeChild(this);
            trace("document removed", parent === null, stage === null, scene.numChildren);
            scene.addChildAt(this, 0);
            trace("document restored", parent === scene, stage === scene, scene.getChildAt(0) === this);
            try
            {
                trace(scene.textSnapshot);
            }
            catch (error:IllegalOperationError)
            {
                trace("textSnapshot", error.errorID);
            }
        }

        private function report(event:Event):void
        {
            trace(event.type, event.target.stage === stage);
        }

        private static function paint(clip:Sprite, color:uint, x:Number, y:Number, w:Number, h:Number):void
        {
            clip.graphics.beginFill(color);
            clip.graphics.drawRect(x, y, w, h);
            clip.graphics.endFill();
        }
    }
}
