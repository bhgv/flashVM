// Copyright (c) 2026 bhgv
// EN: Exercise public E4X method overrides without changing child selection.
// RU: Проверить переопределение открытых методов E4X без изменения выборки детей.
package demo
{
    import flash.display.Sprite;

    public class E4XPrototypeMovie extends Sprite
    {
        // EN: Compare prototype dispatch, explicit AS3 calls and fallback behavior.
        // RU: Сверить вызовы через прототип, явные вызовы AS3 и поиск замены.
        public function E4XPrototypeMovie()
        {
            var node:XML = <root><stamp>child</stamp></root>;
            var dynamicNode:* = node;
            var original:Function = XML.prototype.localName;
            var method:String = "localName";

            XML.prototype.localName = function():String
            {
                return "override:" + XML(this).AS3::localName();
            };
            XML.prototype.stamp = function(suffix:String):String
            {
                return XML(this).AS3::localName() + ":" + suffix;
            };
            trace("node|" + dynamicNode.localName() + "|" + node.AS3::localName());
            trace("child|" + node.stamp + "|" + dynamicNode.stamp("call"));

            XMLList.prototype.length = function():int
            {
                return XMLList(this).AS3::length() + 5;
            };
            var two:* = new XMLList("<a/><b/>");
            var one:* = new XMLList("<solo/>");
            trace("list|" + two.length() + "|" + two.AS3::length() + "|" + one.stamp("list"));

            XML.prototype.stamp = 9;
            try
            {
                dynamicNode.stamp();
            }
            catch (err:TypeError)
            {
                trace("noncallable|" + err.errorID);
            }

            delete XML.prototype.localName;
            try
            {
                dynamicNode.localName();
            }
            catch (missing:TypeError)
            {
                trace("deleted|" + missing.errorID + "|" + (method in dynamicNode));
            }
            XML.prototype.localName = original;
            trace("restored|" + dynamicNode.localName());

            default xml namespace = "urn:test";
            var scoped:* = new XML("<r xmlns='urn:test'><part/></r>");
            trace("namespace|" + scoped.child("part").AS3::length());

            var plain:* = new XML("<r>piece</r>");
            trace("fallback|" + plain.charAt(0));
        }
    }
}
