// Copyright (c) 2026 bhgv
// EN: Exercise expanded E4X names, runtime ABC operands and frame-local XML defaults.
// RU: Проверить полные имена E4X, динамические операнды ABC и пространство имён кадра.
package demo
{
    import flash.display.Sprite;

    public class E4XNamespaceMovie extends Sprite
    {
        private namespace marked = "urn:marked";
        marked var fixedValue:int = 9;

        // EN: Check both kinds of qualified calls, plus fixed field assignment.
        // RU: Проверить оба вида квалифицированного вызова и присваивание полю.
        marked function fixedCall(n:int):int
        {
            return fixedValueFor(n);
        }

        // EN: Read the fixed namespaced field from its declaring class.
        // RU: Прочитать фиксированное поле в пространстве объявляющего класса.
        private function fixedValueFor(n:int):int
        {
            return this.marked::fixedValue + n;
        }

        // EN: Run independent E4X selection and dispatch cases in a document class.
        // RU: Запустить независимые проверки E4X и разрешения имён в классе документа.
        public function E4XNamespaceMovie()
        {
            var ns:Namespace = new Namespace("urn:marked");
            var alt:Namespace = new Namespace("urn:other");
            var local:String = "item";
            var id:String = "id";
            var x:XML = new XML("<r xmlns:m='urn:marked' xmlns:a='urn:other' id='plain' m:id='root'>" +
                "<m:item m:id='A'>one</m:item><a:item a:id='B'>two</a:item>" +
                "<branch xmlns:m='urn:other'><m:item m:id='C'>three</m:item></branch><item>four</item></r>");
            trace("static|" + x.marked::item + "|" + x.@marked::id + "|" + x..marked::item.length() +
                "|" + x..@marked::id.length());
            trace("runtime|" + x.ns::item + "|" + x.ns::[local] + "|" + x..alt::[local].length() +
                "|" + x.@ns::id + "|" + x.@ns::[id] + "|" + x..@alt::[id].length());
            trace("names|" + x.child(new QName(ns, local)) + "|" + x[new QName(alt, local)] +
                "|" + x.attribute(new QName(ns, id)) + "|" + x.elements(new QName(null, local)).length() +
                "|" + x.descendants(new QName(null, local)).length() + "|" + x..item.length());
            trace("wildcard|" + x.*::item.length() + "|" + x.@*::id.length() + "|" + x.@[id] +
                "|" + x.@*.length() + "|" + x..*.length());

            trace("qualified-filter|" + x.*::item.(@marked::id == "A").length() +
                "|" + x..*::item.(@ns::id == "A").length());

            var label:QName = x.ns::item[0].name();
            var attributeName:QName = x.@ns::id[0].name();
            var namedScope:Namespace = x.ns::item[0].namespace();
            trace("expanded-names|" + label.uri + "|" + label.localName + "|" + attributeName.uri +
                "|" + attributeName.localName + "|" + namedScope.prefix + "|" + x.namespace("m").uri +
                "|" + (x.namespace("unbound") === undefined) + "|" + x.item[0].localName());

            x.@ns::[id] = "changed";
            x.@alt::fresh = "created";
            var fresh:QName = new QName(alt, "fresh");
            trace("attribute-write|" + x.@ns::id + "|" + x.attribute(fresh) +
                "|" + (new XML(x.toXMLString())).attribute(fresh));
            trace("attribute-delete|" + (delete x.@ns::[id]) + "|" + x.@ns::id.length() + "|" + x.@id);
            x.@[id] = "computed";
            trace("computed-attribute|" + x.@id + "|" + (delete x.@[id]) + "|" + x.@id.length());

            var tree:XML = new XML("<root xmlns:m='urn:marked'><m:item>old</m:item>" +
                "<keep/><m:item>extra</m:item></root>");
            var retained:XML = tree.ns::item[0];
            tree.ns::[local] = "written";
            tree.alt::created = "new";
            trace("child-write|" + tree.ns::item.length() + "|" + retained +
                "|" + tree.alt::created + "|" + (retained === tree.ns::item[0]));
            var list:XMLList = new XMLList("<a/> <b/>");
            tree.alt::created = list;
            trace("child-list|" + tree.children().length() + "|" + tree.alt::created.length() +
                "|" + (list[0] !== tree.a[0]) + "|" + (tree.a[0].parent() === tree));
            trace("child-delete|" + (delete tree[new QName(ns, local)]) + "|" +
                tree.ns::item.length() + "|" + tree.keep.length() + "|" + (retained.parent() === undefined));
            tree.* = "end";
            trace("child-wildcard|" + tree.toString() + "|" + tree.children().length());

            var dynamic:Object = this;
            var field:String = "fixedValue";
            var method:String = "fixedCall";
            dynamic.ns::[field] = 38;
            trace("traits|" + dynamic.ns::fixedValue + "|" + dynamic.ns::[method](2) +
                "|" + dynamic.ns::fixedCall(4) + "|" + (delete dynamic.ns::[field]));

            var proxy:Object = new NamespaceProxy();
            proxy.ns::[local] = 1;
            trace("proxy|" + proxy.ns::[local] + "|" + proxy.invoke(4) +
                "|" + (delete proxy.ns::[local]) + "|" + proxy..@alt::[id]);
            var invalid:Namespace = null;
            try
            {
                trace(x.invalid::item);
            }
            catch (err:TypeError)
            {
                trace("bad-namespace|" + err.errorID);
            }
            trace("default-scope|" + frameDefaults(x) + "|" + x.item);
        }

        // EN: Set literal and computed XML defaults and retain one in a closure.
        // RU: Задать литеральное и вычисленное пространство XML и сохранить его в замыкании.
        private function frameDefaults(x:XML):String
        {
            default xml namespace = "urn:marked";
            var q:QName = new QName("item");
            var captured:Function = function(value:XML):String
            {
                return [value.item[0].toString(), value.item[1].toString()].join(",");
            };
            var initial:String = [x.item[0].toString(), x.item[1].toString()].join(",");
            var next:Namespace = new Namespace("urn:other");
            default xml namespace = next;
            var generated:XML = <root><item id="yes">generated</item></root>;
            return [q.uri, initial, [x.item[0].toString(), x.item[1].toString()].join(","), captured(x), generated.item.toString(),
                generated.item.@id.toString()].join("|");
        }
    }
}
