/* Copyright (c) 2026 bhgv
 * EN: Use a font registered by a loaded movie after that movie is unloaded.
 * RU: Использовать шрифт, зарегистрированный загруженным фильмом, после его выгрузки.
 */
package demo
{
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.net.URLRequest;
    import flash.text.Font;
    import flash.text.TextField;
    import flash.text.TextFormat;

    public class FontMovie extends MovieClip
    {
        private var loader:Loader; /* Font source until INIT / Источник шрифта до INIT. */

        /* EN: Confirm a fresh owner has no font registrations and start the load.
         * RU: Проверить отсутствие регистраций у нового владельца и запустить загрузку. */
        public function FontMovie()
        {
            trace("before|" + Font.enumerateFonts().length);
            loader = new Loader();
            addChild(loader);
            loader.contentLoaderInfo.addEventListener(Event.INIT, ready);
            loader.contentLoaderInfo.addEventListener(Event.UNLOAD, unloaded);
            loader.load(new URLRequest("fonts.swf"));
        }

        /* EN: Request unload of the source movie.
         * RU: Запросить выгрузку исходного фильма. */
        private function ready(event:Event):void
        {
            loader.contentLoaderInfo.removeEventListener(Event.INIT, ready);
            loader.unload();
        }

        /* EN: Wait one host tick after the unload event to allow collection.
         * RU: После события выгрузки дождаться такта, чтобы дать пройти сборке. */
        private function unloaded(event:Event):void
        {
            loader.contentLoaderInfo.removeEventListener(Event.UNLOAD, unloaded);
            addEventListener(Event.ENTER_FRAME, afterCollection);
        }

        /* EN: Enumerate the retained fonts and paint an embedded glyph in the host movie.
         * RU: Перечислить удерживаемые шрифты и нарисовать встроенный глиф в основном фильме. */
        private function afterCollection(event:Event):void
        {
            removeEventListener(Event.ENTER_FRAME, afterCollection);
            var enumerate:Function = Font.enumerateFonts;
            var fonts:Array = enumerate(false);
            var field:TextField = new TextField();
            field.embedFonts = true;
            field.defaultTextFormat = new TextFormat("ASeries", 16, 0x224466, true);
            field.text = "A";
            field.width = 52;
            field.height = 24;
            field.x = 3;
            field.y = 4;
            field.background = true;
            field.backgroundColor = 0xffeedd;
            addChild(field);
            trace("after|" + fonts.length + "|" + fonts[0].fontName + "|" + fonts[0].hasGlyphs("A") +
                "|" + (loader.content === null) + "|" + (field.embedFonts && field.textWidth > 0));
        }
    }
}
