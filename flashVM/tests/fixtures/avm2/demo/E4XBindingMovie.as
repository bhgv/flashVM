// Copyright (c) 2026 bhgv
// EN: Check namespace replacement, active QName keys, filtered writes and String calls.
// RU: Проверить замену пространств, ключи QName, правки выборок и вызовы String.
package demo
{
    import flash.display.Sprite;

    public class E4XBindingMovie extends Sprite
    {
        private namespace marked = "urn:lexical";
        marked var selected:int = 37;

        // EN: Exercise each XML and ABC path in one SWF 9 document constructor.
        // RU: Выполнить пути XML и ABC в одном конструкторе документа SWF 9.
        public function E4XBindingMovie()
        {
            checkRebinding();
            checkSelections();
            checkStringCalls();
            checkScope(new Namespace("urn:lexical"));
            checkPrototypes();
        }

        // EN: Keep old expanded names and attached attribute identities after a rebind.
        // RU: Сохранить полные имена и идентичность атрибутов после смены привязки.
        private function checkRebinding():void
        {
            var previous:Namespace = new Namespace("p", "urn:old");
            var next:Namespace = new Namespace("p", "urn:new");
            var root:XML = new XML("<p:r xmlns:p='urn:old' p:id='first'><p:item/>" +
                "<branch xmlns:p='urn:shadow'><p:item/></branch></p:r>");
            var child:XML = root.previous::item[0];
            var key:QName = root.@previous::id[0].name();
            var retained:XML = root[key][0];
            root.addNamespace(next);
            root[key] = "second";
            root.@next::id = "new";
            var copy:XML = new XML(root.toXMLString());
            trace("rebind|" + root.namespace("p").uri + "|" + root.name().uri + "|" + child.name().uri +
                "|" + root.branch[0].namespace("p").uri + "|" + (retained === root[key][0]) + "|" +
                retained + "|" + copy[key] + "|" + copy.@next::id);

            var defaults:XML = new XML("<r xmlns='urn:old'><item/></r>");
            defaults.addNamespace(new Namespace("", "urn:new"));
            var plain:XML = <plain/>;
            plain.addNamespace(new Namespace("", "urn:ignored"));
            plain.addNamespace(new Namespace("urn:prefixless"));
            trace("default|" + defaults.namespace("").uri + "|" + defaults.name().uri + "|" +
                defaults.children()[0].name().uri + "|" + plain.namespaceDeclarations().length + "|" +
                plain.inScopeNamespaces().length);
        }

        // EN: Extend filtered lists in their live parents and distinguish attribute QNames from element names.
        // RU: Дописать выборки в живых родителях и различить QName атрибута и элемента.
        private function checkSelections():void
        {
            var root:XML = <r id="attribute"><id>element</id><before/>text<after/></r>;
            var key:QName = root.@id[0].name();
            root[key] = "updated";
            var nodes:XMLList = root.elements("id");
            nodes[nodes.length()] = new XML("<id>added</id>");
            var text:XMLList = root.text();
            text[text.length()] = new XML("more");
            var grouped:XMLList = new XMLList("<a><n/></a><b><n/></b>");
            var parts:XMLList = grouped.elements("n");
            parts[parts.length()] = <n>tail</n>;
            trace("filtered|" + root[key] + "|" + root.id[0] + "|" + root.id[1] + "|" +
                root.text().length() + "|" + root.text()[1] + "|" + root.children()[5].localName() +
                "|" + grouped[0].n.length() + "|" + grouped[1].n.length() + "|" + grouped[1].n[1]);
        }

        // EN: Call String methods on a singleton list and a node, then check a complex receiver.
        // RU: Вызвать String для списка из одного элемента и узла, затем проверить сложный XML.
        private function checkStringCalls():void
        {
            var root:XML = <r><one>hello world</one></r>;
            var split:Array = root.one.split(" ");
            trace("strings|" + split.join("|") + "|" + root.one[0].indexOf("world") + "|" + root.one.split.length());
            try
            {
                root.split(" ");
            }
            catch (err:TypeError)
            {
                trace("complex|" + err.errorID);
            }
        }

        // EN: Resolve a namespace operand from the lexical class without an XML with-scope.
        // RU: Разрешить операнд пространства в области класса вне области XML with.
        private function checkScope(space:Namespace):void
        {
            trace("lexical|" + space::selected);
        }

        // EN: Return a key whose conversion closes over a static method's argument and local.
        // RU: Вернуть ключ, преобразование которого захватывает аргумент и переменную статического метода.
        private static function keyObject(prefix:String):Object
        {
            var suffix:String = "d";
            return {toString: function():String { return prefix + suffix; }};
        }

        // EN: Check native calls, receiver binding, XML membership and CDATA serialization.
        // RU: Проверить нативные вызовы, привязку получателя, оператор in и сериализацию CDATA.
        private function checkPrototypes():void
        {
            XML.prettyPrinting = false;
            var node:XML = <r id="matched"><name>child</name><![CDATA[ ]]></r>;
            var bound:Function = node.AS3::localName;
            var nodes:XMLList = node.*;
            trace("proto|" + (XML.prototype === XML.prototype) + "|" +
                XML.prototype.localName.call(node) + "|" + bound.call(<other/>) + "|" +
                XML.prototype.toString() + "|" + XMLList.prototype.length.apply(nodes, []) +
                "|" + Object.prototype.toString.call(nodes));
            trace("membership|" + ("propertyIsEnumerable" in node) + "|" +
                ("@propertyIsEnumerable" in node) + "|" + ("@id" in node) + "|" +
                ("name" in node) + "|" + node.name + "|" + node.attribute(keyObject("i")));
            trace("cdata|" + node.text()[0].copy().toXMLString() + "|" +
                node.children()[1].nodeKind() + "|" + node.children().length());
        }
    }
}
