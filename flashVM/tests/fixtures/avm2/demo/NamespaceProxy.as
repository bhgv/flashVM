// Copyright (c) 2026 bhgv
// EN: Trace the qualified member names received by a Player 9 Proxy.
// RU: Проверить квалифицированные имена, полученные Proxy Player 9.
package demo
{
    import flash.utils.Proxy;
    import flash.utils.flash_proxy;

    public class NamespaceProxy extends Proxy
    {
        // EN: Show the exact name received by the Proxy.
        // RU: Вывести точное имя, полученное Proxy.
        override flash_proxy function getProperty(name:*):*
        {
            return describe(name);
        }

        // EN: Trace a write, including its qualified key.
        // RU: Вывести запись и её квалифицированный ключ.
        override flash_proxy function setProperty(name:*, value:*):void
        {
            trace("proxy-set|" + describe(name) + "|" + value);
        }

        // EN: Preserve the qualified key beside the trailing argument.
        // RU: Сохранить квалифицированный ключ рядом с последующим аргументом.
        override flash_proxy function callProperty(name:*, ...args):*
        {
            return describe(name) + ":" + args[0];
        }

        // EN: Confirm the exact deletion selector.
        // RU: Подтвердить точное имя удаления.
        override flash_proxy function deleteProperty(name:*):Boolean
        {
            return QName(name).uri == "urn:marked";
        }

        // EN: Preserve the attribute bit of a descendant selector.
        // RU: Сохранить признак атрибута при обращении к потомкам.
        override flash_proxy function getDescendants(name:*):*
        {
            return describe(name);
        }

        // EN: Format local name, URI and attribute bit of a Proxy argument.
        // RU: Записать локальное имя, URI и признак атрибута аргумента Proxy.
        private function describe(name:*):String
        {
            var key:QName = name as QName;
            return key.uri + ":" + key.localName + ":" + flash_proxy::isAttribute(key);
        }
    }
}
