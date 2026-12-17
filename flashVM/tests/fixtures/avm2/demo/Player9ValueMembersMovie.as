/* Copyright (c) 2026 bhgv
 * EN: Check error, name and primitive members with common input and output checks.
 * RU: Проверить члены ошибок, имён и примитивов с общими проверками входов и результатов.
 */
package demo
{
    import flash.display.Sprite;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;

    public final class Player9ValueMembersMovie extends Sprite
    {


        /* EN: Exercise each family and trace the independent expectations.
         * RU: Проверить каждое семейство и вывести результаты независимых проверок. */
        public function Player9ValueMembersMovie()
        {
            errors();
            primitiveConstants();
            nameValues();
        }


        /* EN: Verify the exact constructed error type, message and ID for each public class.
         * RU: Сверить точный тип созданной ошибки, сообщение и ID каждого публичного класса. */
        private function errors():void
        {
            var names:Array = [
                "Error", "ArgumentError", "DefinitionError", "EvalError", "RangeError", "ReferenceError",
                "SecurityError", "SyntaxError", "TypeError", "URIError", "UninitializedError", "VerifyError",
                "flash.errors::EOFError", "flash.errors::IOError", "flash.errors::IllegalOperationError",
                "flash.errors::InvalidSWFError", "flash.errors::MemoryError", "flash.errors::ScriptTimeoutError",
                "flash.errors::StackOverflowError"
            ];
            for each (var name:String in names)
            {
                var type:Class = getDefinitionByName(name) as Class;
                var error:Error = new type("expected", 41);
                trace("error", getQualifiedClassName(error), error.message, error.errorID);
            }
            var edited:Error = new Error();
            trace("default", edited.name, edited.message.length, edited.errorID, edited.getStackTrace() === null);
            edited.name = "FixtureError";
            edited.message = "changed";
            trace("edited", edited.name, edited.message, edited.toString());
        }


        /* EN: Read class members at runtime so Flex cannot substitute SDK constants.
         * RU: Прочитать члены класса при исполнении, чтобы Flex не подставил константы SDK. */
        private function primitiveConstants():void
        {
            var number:* = getDefinitionByName("Number");
            var min:Number = number["MIN_VALUE"];
            trace("limits", min > 0 && min / 2 === 0, number["MAX_VALUE"] === 1.7976931348623157e308,
                number["POSITIVE_INFINITY"] === 1 / 0, number["NEGATIVE_INFINITY"] === -1 / 0,
                typeof number["NaN"] === "number" && isNaN(number["NaN"]));
            var signed:* = getDefinitionByName("int");
            var unsigned:* = getDefinitionByName("uint");
            trace("integers", signed["MIN_VALUE"], signed["MAX_VALUE"], unsigned["MIN_VALUE"], unsigned["MAX_VALUE"],
                new int(4294967295), new uint(-1));
            var array:* = getDefinitionByName("Array");
            trace("sort flags", array["CASEINSENSITIVE"], array["NUMERIC"], array["RETURNINDEXEDARRAY"],
                array["UNIQUESORT"]);
            var add:Function = function(left:int, right:int):int
            {
                return left + right;
            };
            trace("function", add.length, add(5, 6));
        }


        /* EN: Check counted namespaces and QNames, including a wildcard name.
         * RU: Проверить Namespace и QName со строками известной длины и подстановкой. */
        private function nameValues():void
        {
            var uri:Namespace = new Namespace("test", "urn:fixture");
            var exact:QName = new QName(uri, "name");
            var any:QName = new QName(null, "all");
            trace("names", uri.toString(), uri.valueOf(), exact.toString(), exact.valueOf() === exact, any.toString());
            var xml:XML = new XML("<root/>");
            trace("xml identity", xml.AS3::length(), xml.AS3::valueOf() === xml);
        }
    }
}
