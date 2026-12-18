/* Copyright (c) 2026 bhgv
 * EN: Exercise guest System requests from a verified owner input sequence.
 * RU: Проверить команды System при доверенной последовательности ввода владельца.
 */
package demo
{
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.KeyboardEvent;
    import flash.external.ExternalInterface;
    import flash.system.Security;
    import flash.system.SecurityPanel;
    import flash.system.System;
    import flash.utils.setTimeout;

    public final class Player9SystemCommandsMovie extends Sprite
    {
        private var frames:uint;


        /* EN: Register observers and test the argument and gesture checks off-stage input.
         * RU: Установить наблюдателей и проверить аргументы и отсутствие жеста. */
        public function Player9SystemCommandsMovie()
        {
            Security.showSettings();
            Security.showSettings(SecurityPanel.PRIVACY);
            try
            {
                System.setClipboard(null);
            }
            catch (invalid:TypeError)
            {
                trace("null clipboard", invalid.errorID);
            }
            try
            {
                System.setClipboard("outside input");
            }
            catch (blocked:SecurityError)
            {
                trace("clipboard denied", blocked.errorID);
            }
            addEventListener(Event.ENTER_FRAME, countFrame);
            stage.addEventListener(KeyboardEvent.KEY_DOWN, commands);
            try
            {
                stage.dispatchEvent(new KeyboardEvent(KeyboardEvent.KEY_DOWN));
            }
            catch (synthetic:SecurityError)
            {
                trace("synthetic clipboard denied", synthetic.errorID);
            }
            ExternalInterface.addCallback("frameCount", function():uint { return frames; });
            ExternalInterface.addCallback("resume", resume);
        }


        /* EN: Count only real timeline entries. / RU: Считать только реальные входы в кадр. */
        private function countFrame(event:Event):void
        {
            ++frames;
        }


        /* EN: Submit the clipboard and debugger requests during the native keyboard callback.
         * RU: Передать буфер обмена и команды отладки из обработчика нативной клавиатуры. */
        private function commands(event:KeyboardEvent):void
        {
            System.setClipboard("копия ✓");
            setTimeout(function():void {}, 60000);
            System.exit(257);
            System.pause();
            trace("commands", event.keyCode);
        }


        /* EN: Ask the owner to resume from an explicitly admitted container entry.
         * RU: Возобновить исполнение через явно разрешённый вызов контейнера. */
        private function resume():void
        {
            System.resume();
            trace("resumed");
        }
    }
}
