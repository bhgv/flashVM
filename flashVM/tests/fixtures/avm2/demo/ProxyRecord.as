// Copyright (c) 2026 bhgv
// EN: Back a script-defined Proxy with a map and deterministic enumeration.
// RU: Хранить значения авторского Proxy в словаре с заданным порядком перебора.
package demo
{
    import flash.utils.Proxy;
    import flash.utils.flash_proxy;

    public class ProxyRecord extends Proxy
    {
        public var fixed:String;
        private var values:Object = {};

        // EN: Initialize the built-in Proxy base. / RU: Инициализировать базу Proxy.
        public function ProxyRecord()
        {
            super();
        }

        // EN: Return a normal method value. / RU: Вернуть значение обычного метода.
        public function direct():String
        {
            return fixed;
        }

        // EN: Read the QName's full spelling. / RU: Прочитать полное имя QName.
        override flash_proxy function getProperty(name:*):*
        {
            var q:QName = name as QName;
            return q.localName == "invoke" ? computedCall : values[q.toString()];
        }

        // EN: Select the Function returned by a computed property read.
        // RU: Вернуть функцию при чтении вычисленного имени.
        private function computedCall(value:int):String
        {
            return "invoke:" + value;
        }

        // EN: Store under the QName's full spelling. / RU: Записать по полному имени QName.
        override flash_proxy function setProperty(name:*, value:*):void
        {
            var q:QName = name as QName;
            values[q.toString()] = value;
        }

        // EN: Check a counted local name. / RU: Проверить локальное имя.
        override flash_proxy function hasProperty(name:*):Boolean
        {
            return name in values;
        }

        // EN: Delete a dynamic key. / RU: Удалить динамическое имя.
        override flash_proxy function deleteProperty(name:*):Boolean
        {
            return delete values[name.toString()];
        }

        // EN: Show the forwarded name and arguments. / RU: Показать переданные имя и аргументы.
        override flash_proxy function callProperty(name:*, ...args):*
        {
            return name.localName + ":" + args.join(",");
        }

        // EN: Yield two indices, then stop. / RU: Вернуть два индекса, затем завершить перебор.
        override flash_proxy function nextNameIndex(index:int):int
        {
            return index < 2 ? index + 1 : 0;
        }

        // EN: Read a name at index. / RU: Прочитать имя по индексу.
        override flash_proxy function nextName(index:int):String
        {
            return index == 1 ? "a" : "b";
        }

        // EN: Read a value at index. / RU: Прочитать значение по индексу.
        override flash_proxy function nextValue(index:int):*
        {
            return index == 1 ? "1" : "2";
        }
    }
}
