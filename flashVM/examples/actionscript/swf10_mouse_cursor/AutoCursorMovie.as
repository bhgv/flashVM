// Copyright (c) 2026 bhgv
// EN: Original scene for AUTO hit selection, preference changes and detached targets.
// RU: Оригинальная сцена для AUTO, изменения предпочтения и удаления целей.
package
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.display.SimpleButton;
    import flash.events.MouseEvent;
    import flash.ui.Mouse;
    import flash.ui.MouseCursor;

    public final class AutoCursorMovie extends MovieClip
    {
        private var button:Sprite; // Clickable ancestor / Предок-кнопка.

        // EN: Build independent hit regions in stage pixels.
        // RU: Создать независимые области попадания в пикселях сцены.
        public function AutoCursorMovie()
        {
            super();
            stop(); // Freeze movie playback but keep input active / Остановить кадры, оставить ввод.
            Mouse.cursor = MouseCursor.AUTO; // Retain a logical automatic request / Запрос AUTO.
            button = new Sprite();
            button.buttonMode = true; // An ancestor may supply the hand / Курсор задаёт предок.
            button.x = 20;
            button.y = 20;
            button.addChild(box()); // The actual hit is a plain descendant / Цель — обычный потомок.
            addChild(button);
            button.addEventListener(MouseEvent.CLICK, clicked);
            var off:Sprite = box();
            off.x = 65;
            off.y = 20;
            off.buttonMode = true;
            off.useHandCursor = false; // Explicit opt-out / Явный отказ.
            addChild(off);

            // EN: Four separate state objects; only the hit region selects the button.
            // RU: Четыре независимых состояния; попадание определяется hitTestState.
            var nativeButton:SimpleButton = new SimpleButton();
            nativeButton.upState = box();
            nativeButton.overState = box();
            nativeButton.downState = box();
            nativeButton.hitTestState = box();
            nativeButton.x = 20;
            nativeButton.y = 90;
            addChild(nativeButton);
            trace("ready", Mouse.cursor, stage != null);
        }

        // EN: Create one owned square; caller attaches it to the desired parent.
        // RU: Создать квадрат; вызывающий прикрепляет его к нужному предку.
        private function box():Sprite
        {
            var sprite:Sprite = new Sprite();
            sprite.graphics.beginFill(0x447766);
            sprite.graphics.drawRect(0, 0, 30, 30);
            sprite.graphics.endFill();
            return sprite;
        }

        // EN: First real click changes preference; the next detaches the same subtree.
        // RU: Первый реальный щелчок меняет предпочтение; второй удаляет поддерево.
        private function clicked(event:MouseEvent):void
        {
            trace("click", Mouse.cursor);
            if (button.useHandCursor)
            {
                button.useHandCursor = false;
            }
            else
            {
                removeChild(button);
            }
        }
    }
}
