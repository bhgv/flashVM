/* Copyright (c) 2026 bhgv
 * EN: Give the external compiler Channel signatures. The film uses the native class.
 * RU: Предоставить внешнему компилятору сигнатуры Channel. Фильм использует нативный класс.
 */
package flashvm {
    public final class Channel {
        // EN: Declare named open. RU: Объявить открытие именованного канала.
        public static function open(path:String):Channel {
            return null;
        }

        // EN: Declare value send. RU: Объявить передачу значения.
        public function send(value:*):void {
        }

        // EN: Declare value receive. RU: Объявить получение значения.
        public function recv():* {
            return undefined;
        }
    }
}
