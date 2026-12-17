/* Copyright (c) 2026 bhgv
 * EN: Verify exact global class lengths via dynamic lookup and check read-only behavior.
 * RU: Сверить длины глобальных классов динамическим поиском и проверить запрет записи.
 */
package demo
{
    import flash.display.Sprite;

    public final class Player9ClassLengthsMovie extends Sprite
    {
        /* EN: Exercise each real class at runtime instead of inlining SDK constants.
         * RU: Прочитать каждый класс во время исполнения без подстановки констант SDK. */
        public function Player9ClassLengthsMovie()
        {
            readLength("Error", Error);
            readLength("ArgumentError", ArgumentError);
            readLength("Array", Array);
            readLength("Boolean", Boolean);
            readLength("DefinitionError", DefinitionError);
            readLength("EvalError", EvalError);
            readLength("Namespace", Namespace);
            readLength("QName", QName);
            readLength("RangeError", RangeError);
            readLength("ReferenceError", ReferenceError);
            readLength("RegExp", RegExp);
            readLength("SecurityError", SecurityError);
            readLength("SyntaxError", SyntaxError);
            readLength("TypeError", TypeError);
            readLength("URIError", URIError);
            readLength("UninitializedError", UninitializedError);
            readLength("VerifyError", VerifyError);
            for each (var fixed:Object in [Array, Boolean, QName, Error, RangeError])
            {
                try
                {
                    fixed["length"] = 99;
                    trace("unexpected write");
                }
                catch (error:ReferenceError)
                {
                    trace("read-only", error.errorID, fixed["length"]);
                }
            }
        }


        /* EN: Exercise a dynamic static-member read on the supplied builtin class.
         * RU: Динамически прочитать статическое свойство переданного встроенного класса. */
        private function readLength(name:String, kind:Object):void
        {
            trace(name, kind["length"]);
        }
    }
}
