/* Copyright (c) 2026 bhgv
 * EN: Observe AVM2 host input, hit ordering and keyboard focus.
 * RU: Наблюдать ввод AVM2, порядок выбора цели и фокус клавиатуры.
 */
package demo
{
    import flash.display.InteractiveObject;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.events.FocusEvent;
    import flash.events.KeyboardEvent;
    import flash.events.MouseEvent;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public class InputMovie extends MovieClip
    {
        private var panel:Sprite;
        private var lower:Sprite;
        private var upper:Sprite;

        public function InputMovie()
        {
            var lookup:Function = getDefinitionByName;
            trace("class|" + getQualifiedClassName(this) + "|" + getQualifiedSuperclassName(this) +
                "|" + (lookup("demo::InputMovie") === InputMovie) +
                "|" + (getDefinitionByName("flash.display.Sprite") === Sprite));
            try
            {
                lookup("demo.Missing");
            }
            catch (e:ReferenceError)
            {
                trace("missing|" + e.errorID);
            }
            panel = new Sprite();
            lower = new Sprite();
            upper = new Sprite();
            lower.x = 20;
            lower.y = 10;
            lower.scaleX = 2;
            var art:Shape = new Shape();
            art.graphics.beginFill(0x806020);
            art.graphics.drawRect(0, 0, 23, 34);
            art.graphics.endFill();
            lower.addChild(art);
            upper.graphics.beginFill(0xFEDCBA);
            upper.graphics.drawRect(20, 10, 46, 34);
            upper.graphics.endFill();
            upper.mouseEnabled = false;
            panel.addChild(lower);
            panel.addChild(upper);
            addChild(panel);
            var stencil:Shape = new Shape();
            stencil.graphics.beginFill(0);
            stencil.graphics.drawRect(20, 10, 40, 34);
            stencil.graphics.endFill();
            panel.addChild(stencil);
            lower.mask = stencil;
            trace("mask|" + (lower.mask === stencil));
            stage.addEventListener(FocusEvent.FOCUS_IN, focusChanged);
            stage.addEventListener(FocusEvent.FOCUS_OUT, focusChanged);
            stage.focus = lower;
            stage.focus = upper;
            stage.focus = lower;
            trace("focus|" + (stage.focus === lower && lower is InteractiveObject && !(art is InteractiveObject)));
            stage.addEventListener(MouseEvent.MOUSE_DOWN, capture, true);
            stage.addEventListener(MouseEvent.MOUSE_MOVE, outside);
            lower.addEventListener(MouseEvent.MOUSE_OVER, over);
            lower.addEventListener(MouseEvent.MOUSE_OUT, out);
            lower.addEventListener(MouseEvent.MOUSE_DOWN, down);
            lower.addEventListener(MouseEvent.MOUSE_UP, up);
            lower.addEventListener(MouseEvent.MOUSE_WHEEL, wheel);
            lower.addEventListener(MouseEvent.CLICK, clicked);
            panel.addEventListener(MouseEvent.MOUSE_MOVE, moved);
            stage.addEventListener(MouseEvent.CLICK, otherClick);
            stage.addEventListener(KeyboardEvent.KEY_DOWN, key);
            stage.addEventListener(KeyboardEvent.KEY_UP, key);
            lower.addEventListener("probe", probe);
            lower.dispatchEvent(new MouseEvent("probe", false, false, 4, 5, upper, true));
        }

        /* EN: Confirm the typed focus event bubbles with its original endpoints.
         * RU: Сверить всплытие типизированного события фокуса с исходными целями. */
        private function focusChanged(e:FocusEvent):void
        {
            trace("focus-event|" + e.type + "|" + (e.target === lower) +
                "|" + (e.relatedObject === upper) + "|" + e.eventPhase);
        }

        private function probe(e:MouseEvent):void
        {
            trace("probe|" + e.stageX + "|" + e.stageY + "|" + (e.relatedObject === upper) + "|" + e.ctrlKey);
            e.relatedObject = panel;
            var cloned:MouseEvent = e.clone() as MouseEvent;
            trace("related|" + (e.relatedObject === panel) + "|" + (cloned.relatedObject === panel));
            e.localX = 6;
            trace("local|" + e.stageX);
        }

        private function capture(e:MouseEvent):void
        {
            trace("capture|" + e.eventPhase + "|" + (e.target === lower) + "|" + (e.currentTarget === stage));
        }

        private function over(e:MouseEvent):void
        {
            trace("over|" + (e.relatedObject === stage));
        }

        private function out(e:MouseEvent):void
        {
            trace("out|" + (e.relatedObject === panel));
        }

        private function down(e:MouseEvent):void
        {
            trace("down|" + e.stageX + "|" + e.stageY + "|" + e.localX + "|" + e.localY + "|" +
                e.buttonDown + "|" + e.ctrlKey + "|" + (stage.mouseX === e.stageX && lower.mouseX === e.localX));
            e.updateAfterEvent();
        }

        private function outside(e:MouseEvent):void
        {
            if (e.stageX === 63)
            {
                trace("masked|" + (e.target === stage));
            }
        }

        private function up(e:MouseEvent):void
        {
            trace("up|" + e.buttonDown);
        }

        private function wheel(e:MouseEvent):void
        {
            trace("wheel|" + e.delta + "|" + e.buttonDown);
        }

        private function clicked(e:MouseEvent):void
        {
            trace("click|" + e.eventPhase);
            panel.mouseChildren = false;
            stage.focus = null;
        }

        private function moved(e:MouseEvent):void
        {
            trace("move|" + (e.target === panel) + "|" + e.eventPhase);
        }

        private function otherClick(e:MouseEvent):void
        {
            trace("bubble|" + e.eventPhase + "|" + (e.target === lower));
        }

        private function key(e:KeyboardEvent):void
        {
            e.updateAfterEvent();
            trace(e.type + "|" + e.keyCode + "|" + e.charCode + "|" + e.ctrlKey + "|" + (e.target === lower) + "|" + e.eventPhase);
        }
    }
}
