// Copyright (c) 2026 bhgv
// EN: Verify that an exception in a document constructor is reported once.
// RU: Проверить, что исключение из конструктора документа сообщается один раз.
package demo {
    import flash.display.Sprite;

    public class Fails extends Sprite {
        // EN: Emit an observable effect and then fail construction.
        // RU: Выполнить наблюдаемое действие и прервать создание документа.
        public function Fails() {
            super();
            trace("constructor started");
            throw "constructor failed";
        }
    }
}
