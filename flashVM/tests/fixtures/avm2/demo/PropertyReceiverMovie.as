/* Copyright (c) 2026 bhgv
 * EN: Check error dispatch and evaluation order for missing property receivers.
 * RU: Проверить исключения и порядок вычислений для отсутствующих получателей свойств.
 */
package demo
{
    import flash.display.Sprite;


    public final class PropertyReceiverMovie extends Sprite
    {


        /* EN: Exercise both missing values without coercing undefined to null.
         * RU: Проверить оба отсутствующих значения без приведения undefined к null. */
        public function PropertyReceiverMovie()
        {
            run("null", null);
            run("undefined", undefined);
            keyOrder();
        }


        /* EN: Return the catchable TypeError ID from operation, or zero on success.
         * RU: Вернуть номер перехваченного TypeError операции либо ноль при успехе. */
        private function typeError(operation:Function):int
        {
            try
            {
                operation();
            }
            catch (error:TypeError)
            {
                return error.errorID;
            }
            return 0;
        }


        /* EN: Check static, computed and QName forms against the supplied receiver.
         * RU: Проверить статические, вычисляемые и QName-формы на заданном получателе. */
        private function run(label:String, receiver:*):void
        {
            var name:String = "member";
            var qualified:QName = new QName(new Namespace("urn:missing"), name);
            trace(label, "static",
                typeError(function():* { return receiver.member; }),
                typeError(function():void { receiver.member = 2; }),
                typeError(function():* { return receiver.member(); }),
                typeError(function():* { return new receiver.member(); }),
                typeError(function():* { return delete receiver.member; }));
            trace(label, "computed",
                typeError(function():* { return receiver[name]; }),
                typeError(function():void { receiver[name] = 2; }),
                typeError(function():void { receiver[name](); }),
                typeError(function():* { return new receiver[name](); }),
                typeError(function():* { return delete receiver[name]; }));
            trace(label, "qualified",
                typeError(function():* { return receiver[qualified]; }),
                typeError(function():* { return delete receiver[qualified]; }));
        }


        /* EN: A computed key is resolved before the missing receiver raises TypeError.
         * RU: Вычисляемое имя разрешается до TypeError отсутствующего получателя. */
        private function keyOrder():void
        {
            var receiver:* = null;
            var attempts:int = 0;
            var key:Object = {
                toString: function():String
                {
                    ++attempts;
                    return "member";
                }
            };
            var id:int = typeError(function():void { receiver[key](); });
            trace("key order", id, attempts);
        }
    }
}
