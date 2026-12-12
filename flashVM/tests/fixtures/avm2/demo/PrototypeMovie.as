/* Copyright (c) 2026 bhgv
 * EN: Compare ABC prototype tests with typed tests for builtins and authored classes.
 * RU: Сравнить проверки прототипов и типов ABC для встроенных и авторских классов.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.Sprite;
    import flash.utils.ByteArray;
    import flash.utils.IDataInput;

    public final class PrototypeMovie extends MovieClip
    {
        /* EN: Check both kinds of membership and the runtime operand errors.
         * RU: Проверить оба вида принадлежности и ошибки операндов во время исполнения. */
        public function PrototypeMovie()
        {
            var authored:* = new Derived();
            trace("authored|" + (authored instanceof Derived) + "|" + (authored instanceof Base) + "|" +
                (authored instanceof Marker) + "|" + (authored is Marker) + "|" + (authored instanceof Sprite));
            var bytes:* = new ByteArray();
            trace("native|" + (bytes instanceof ByteArray) + "|" + (bytes instanceof IDataInput) + "|" +
                (bytes is IDataInput) + "|" + ((bytes as ByteArray) === bytes) + "|" + (bytes instanceof Object));
            var number:* = 5;
            var empty:* = null;
            trace("scalar|" + (number instanceof Number) + "|" + (number instanceof int) + "|" +
                (number is int) + "|" + (empty instanceof Object));
            trace("classText|" + Marker);
            checkError(authored, {});
            checkError(undefined, Base);
        }


        /* EN: Evaluate dynamic operands so that the ABC handler chooses the error.
         * RU: Передать динамические операнды, чтобы ошибку выбрал обработчик ABC. */
        private function checkError(left:*, right:*):void
        {
            try
            {
                trace(left instanceof right);
            }
            catch (error:TypeError)
            {
                trace("typeError|" + error.errorID);
            }
        }
    }
}

/* EN: Provide an interface separate from the prototype chain.
 * RU: Задать интерфейс отдельно от цепочки прототипов. */
interface Marker
{
}

/* EN: Provide the authored root of an otherwise native display hierarchy.
 * RU: Задать авторский корень нативной иерархии объектов сцены. */
import flash.display.Sprite;

class Base extends Sprite
{
}

/* EN: Supply both a superclass and an implemented interface.
 * RU: Задать и суперкласс, и реализованный интерфейс. */
final class Derived extends Base implements Marker
{
}
