// Copyright (c) 2026 bhgv
// EN: Fail a lazy class initializer with an observable side effect and error.
// RU: Завершить ленивый инициализатор класса с видимым эффектом и исключением.
package demo
{
    public class BrokenStatics
    {
        public static var value:int = fail();         // Read from a document's protected range.


        // EN: The caller catches the error from the first access to the definition.
        // RU: Вызывающий код перехватывает ошибку первого обращения к определению.
        private static function fail():int
        {
            trace("static fail once");
            throw new Error("failed initializer");
        }
    }
}
