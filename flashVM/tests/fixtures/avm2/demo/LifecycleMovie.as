/* Copyright (c) 2026 bhgv
 * EN: Check bubbling and staged descendants across display-list edits.
 * RU: Проверить всплытие событий и потомков на Stage при изменении списка.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.Event;

    public class LifecycleMovie extends MovieClip
    {
        private var a:Sprite;
        private var b:Sprite;
        private var branch:Sprite;
        private var leaf:Sprite;
        private var moveInHandler:Boolean;

        public function LifecycleMovie()
        {
            a = new Sprite();
            b = new Sprite();
            branch = new Sprite();
            leaf = new Sprite();
            addChild(a);
            addChild(b);
            branch.addChild(leaf);
            a.addEventListener(Event.ADDED, observe);
            a.addEventListener(Event.REMOVED, observe);
            b.addEventListener(Event.ADDED, observe);
            b.addEventListener(Event.REMOVED, observe);
            branch.addEventListener(Event.REMOVED, redirect);
            branch.addEventListener(Event.ADDED_TO_STAGE, membership);
            branch.addEventListener(Event.REMOVED_FROM_STAGE, membership);
            leaf.addEventListener(Event.ADDED_TO_STAGE, membership);
            leaf.addEventListener(Event.REMOVED_FROM_STAGE, membership);
            a.addChildAt(branch, 0);
            a.addChild(branch);
            a.setChildIndex(branch, 0);
            b.addChild(branch);
            b.removeChildAt(0);
            trace("detached|" + (branch.parent === null && leaf.stage === null));
            a.addChild(branch);
            moveInHandler = true;
            a.removeChild(branch);
            trace("redirect|" + (branch.parent === b) + "|" + (leaf.stage === stage));
        }

        private function observe(e:Event):void
        {
            trace(e.type + "|" + (e.currentTarget === a ? "a" : "b") + "|" +
                (branch.parent === e.currentTarget) + "|" + e.eventPhase);
        }

        private function membership(e:Event):void
        {
            trace(e.type + "|" + (e.target === branch ? "branch" : "leaf") + "|" +
                (e.target.stage === stage) + "|" + e.eventPhase);
        }

        private function redirect(e:Event):void
        {
            if (moveInHandler)
            {
                moveInHandler = false;
                b.addChild(branch);
            }
        }
    }
}
