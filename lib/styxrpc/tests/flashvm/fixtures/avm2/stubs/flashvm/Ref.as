/* Copyright (c) 2026 bhgv
 * EN: Give the external compiler Ref signatures. The film uses the native class.
 * RU: Предоставить внешнему компилятору сигнатуры Ref. Фильм использует нативный класс.
 */
package flashvm {
    public final class Ref {
        // EN: Declare construction from a value or owner and key.
        // RU: Объявить конструктор со значением либо владельцем и ключом.
        public function Ref(value:*, key:* = undefined) {
        }

        // EN: Declare capture of a named activation slot. RU: Объявить захват именованного слота активации.
        public static function lexical(name:String):Ref {
            return null;
        }

        // EN: Queue detached data. RU: Предложить отделённые данные.
        public function offer(data:Object):Boolean {
            return false;
        }

        // EN: Receive the next proposal as creator. RU: Принять предложение создателем.
        public function recvOffer():Object {
            return null;
        }

        // EN: Conditionally replace the typed value. RU: Условно заменить классовое значение.
        public function commitOffer(receipt:Object, value:*):Boolean {
            return false;
        }

        // EN: Declare a cell read. RU: Объявить чтение ячейки.
        public function get value():* {
            return undefined;
        }

        // EN: Declare a cell write. RU: Объявить запись в ячейку.
        public function set value(next:*):void {
        }
    }
}
