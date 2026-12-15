/* Copyright (c) 2026 bhgv
 * EN: Observe the native Tab order, cancellation and exclusion of a subtree.
 * RU: Проверить нативный порядок Tab, отмену и исключение поддерева.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.events.FocusEvent;
    import flash.events.KeyboardEvent;
    import flash.ui.Keyboard;

    public class TabMovie extends MovieClip
    {
        private var blocked:Boolean = false;

        /* EN: Make named candidates with explicit order and an excluded subtree.
         * RU: Создать именованных кандидатов с явным порядком и исключённым поддеревом. */
        public function TabMovie()
        {
            var group:Sprite = new Sprite();
            group.tabChildren = false;
            group.addChild(candidate("excluded", 0));
            addChild(group);
            var disabled:MovieClip = new MovieClip();
            disabled.name = "disabled";
            var initiallyEnabled:Boolean = disabled.enabled;
            disabled.enabled = false;
            disabled.tabEnabled = true;
            disabled.tabIndex = 0;
            addChild(disabled);
            trace("tab|enabled|" + initiallyEnabled + "|" + !disabled.enabled + "|" + disabled.mouseEnabled);
            var first:Sprite = candidate("first", 1);
            var second:Sprite = candidate("second", 70000);
            addChild(second);
            addChild(first);
            trace("tab|properties|" + first.tabEnabled + "|" + second.tabIndex + "|" + group.tabChildren);
            stage.addEventListener(FocusEvent.KEY_FOCUS_CHANGE, preview);
            stage.addEventListener(FocusEvent.FOCUS_IN, entered);
            stage.addEventListener(FocusEvent.FOCUS_OUT, leaving);
            stage.addEventListener(KeyboardEvent.KEY_DOWN, enableDocumentTabs);
            stage.tabChildren = false;
            trace("tab|stage|" + stage.tabEnabled + "|" + stage.tabIndex + "|" + stage.tabChildren + "|" + tabChildren);
            try
            {
                stage.tabEnabled = true;
            }
            catch (error:Error)
            {
                trace("tab|stage tabEnabled|" + error.errorID);
            }
            try
            {
                stage.tabIndex = 42;
            }
            catch (error:Error)
            {
                trace("tab|stage tabIndex|" + error.errorID);
            }
        }


        /* EN: Turn document traversal back on through Stage after the host tests its exclusion.
         * RU: Снова включить обход документа через Stage после проверки исключения хостом. */
        private function enableDocumentTabs(event:KeyboardEvent):void
        {
            if (event.keyCode == Keyboard.ESCAPE)
            {
                trace("tab|blocked document|" + (stage.focus === null));
                stage.tabChildren = true;
                trace("tab|restored document|" + tabChildren);
                stage.focus = stage;
                stage.focus = stage;
                trace("tab|stage selected|" + (stage.focus === stage));
            }
            if (event.keyCode == Keyboard.TAB && stage.focus === stage)
            {
                trace("tab|stage keyboard|" + (event.target === stage) + "|" + event.eventPhase);
            }
        }

        /* EN: Create one selectable Sprite with public name and a tab index.
         * RU: Создать выбираемый Sprite с публичным именем и индексом Tab. */
        private function candidate(label:String, order:int):Sprite
        {
            var child:Sprite = new Sprite();
            child.name = label;
            child.tabEnabled = true;
            child.tabIndex = order;
            return child;
        }

        /* EN: Cancel the first forward transition to the second candidate.
         * RU: Отменить первый переход вперёд ко второму кандидату. */
        private function preview(e:FocusEvent):void
        {
            trace("tab|preview|" + e.relatedObject.name + "|" + e.shiftKey + "|" + e.keyCode + "|" + e.cancelable);
            if (!blocked && e.relatedObject.name === "second")
            {
                blocked = true;
                e.preventDefault();
            }
        }

        /* EN: Record the new owner of keyboard focus after publication.
         * RU: Записать нового владельца клавиатурного фокуса после публикации. */
        private function entered(e:FocusEvent):void
        {
            if (e.target === stage)
            {
                trace("tab|stage focus in|" + (e.currentTarget === stage) + "|" +
                    (e.relatedObject === null) + "|" + e.eventPhase);
            }
            else
            {
                trace("tab|enter|" + stage.focus.name);
            }
        }


        /* EN: Confirm leaving Stage when the keyboard selects the first document child.
         * RU: Проверить уход фокуса со Stage при выборе первого потомка документа клавиатурой. */
        private function leaving(e:FocusEvent):void
        {
            if (e.target === stage)
            {
                trace("tab|stage focus out|" + e.relatedObject.name + "|" + e.eventPhase);
            }
        }
    }
}
