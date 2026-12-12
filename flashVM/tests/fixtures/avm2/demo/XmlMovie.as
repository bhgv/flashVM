/* Copyright (c) 2026 bhgv
 * EN: Exercise E4X literal escaping, child and attribute lookups and list coercion.
 * RU: Проверить экранирование E4X, поиск детей и атрибутов и приведение списка.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.utils.getQualifiedClassName;

    public class XmlMovie extends MovieClip
    {
        /* EN: Confirm active XML opcodes produce the same selected nodes and text.
         * RU: Проверить, что инструкции XML возвращают ожидаемые узлы и текст. */
        public function XmlMovie()
        {
            var label:String = 'A<&';
            var key:String = '"&<';
            var fragment:XML = <label>B</label>;
            var book:XML = <book><item id={key}><label>{label}</label></item><item id="2">{fragment}</item></book>;
            var items:XMLList = book.item;
            trace("children|" + items.length() + "|" + book.*.length() + "|" + (items[0] === book.item[0]));
            trace("desc|" + book..label.length() + "|" + book..label[0].toString() + "|" + book..label[1]);
            trace("attr|" + items[0].@id + "|" + book..@id.length() + "|" + items[1].attribute("id"));
            trace("methods|" + book.children().length() + "|" + book.descendants("label").length()
                + "|" + book.elements("item").length() + "|" + book["item"]["1"].attributes().length());
            trace("serialized|" + (book.toXMLString().indexOf("&quot;&amp;&lt;") >= 0)
                + "|" + (book.toXMLString().indexOf("A&lt;&amp;") >= 0));
            var list:XMLList = new XMLList("<x>one</x><x>two</x>");
            trace("list|" + list.length() + "|" + list[1] + "|" + (list[20] === undefined)
                + "|" + typeof list + "|" + getQualifiedClassName(list));
            trace("cast|" + (XML(book) === book) + "|" + (new XML(book) !== book)
                + "|" + (book is XML) + "|" + (new XML() + ""));
            book.@title = 'new"<&';
            items[0].@id = 42;
            book.elements("item")[1].@code = "keep";
            trace("write|" + book.@title + "|" + book.item[0].@id
                + "|" + book.item[1].@code + "|" + (book.toXMLString().indexOf("new&quot;&lt;&amp;") >= 0));
            trace("delete|" + (delete book.@title) + "|" + (delete items[0].@*) + "|"
                + book.@title.length() + "|" + items[0].attributes().length() + "|" + items[1].attributes().length());
            var deep:XML = book.copy();
            var copied:XMLList = items.copy();
            copied[1].@code = "local";
            trace("tree|" + (items.parent() === book) + "|" + (book.parent() === undefined) +
                "|" + items[1].childIndex() + "|" + book.childIndex() + "|" + items[1].nodeKind());
            trace("deep|" + (deep !== book && deep.item[1] !== items[1]) + "|" +
                (deep.item[1].parent() === deep) + "|" + deep.item[1].label + "|" +
                (copied.parent() === undefined) + "|" + items[1].@code + "|" + copied[1].@code);
            trace("content|" + book.hasComplexContent() + "|" + !items.hasSimpleContent() + "|" +
                list.hasComplexContent() + "|" + book..label[0].hasSimpleContent() + "|" +
                !book..label[0].hasComplexContent() + "|" + items[1].@code.hasSimpleContent() + "|" +
                book.missing.hasSimpleContent() + "|" + !book.missing.hasComplexContent());
            var mixed:XML = new XML("<root tag='root'><a>one<child>skip</child>two</a><a><![CDATA[three<]]></a></root>");
            var pieces:XMLList = mixed.a.text();
            trace("text|" + pieces.length() + "|" + pieces[0] + "|" + pieces[1] + "|" + pieces[2] + "|" +
                (pieces[0].parent() === mixed.a[0]) + "|" + mixed.text().length());
            var firstChildren:XMLList = mixed.a.child("0");
            trace("childIndex|" + firstChildren.length() + "|" + firstChildren[0] + "|" +
                firstChildren[1] + "|" + mixed.a.child(1)[0] + "|" + mixed.a.child(99).length() +
                "|" + mixed.child("@tag"));
            for (var index:* in firstChildren)
            {
                trace("xmlKey|" + typeof index + "|" + index);
            }
            for each (var item:XML in firstChildren)
            {
                trace("xmlItem|" + item);
            }
            var first:XML = new XML("<r xmlns='urn:u' xmlns:p='urn:a' p:q='x' b='y'><child>value</child></r>");
            var second:XML = new XML("<z:r xmlns:z='urn:u' xmlns:v='urn:a' b='y' v:q='x'><z:child>value</z:child></z:r>");
            var different:XML = new XML("<r xmlns='urn:u' xmlns:p='urn:b' p:q='x' b='y'><child>value</child></r>");
            trace("equals|" + (first == second) + "|" + (first === second) + "|" + (first != different) +
                "|" + (first != "value") + "|" + (list.copy() == list));
            var missing:* = first.missing;
            trace("listEquals|" + (missing == undefined) + "|" + (missing == null) +
                "|" + (list[0] == "one") + "|" + (firstChildren[0] == list[0]));
            trace("contains|" + first.contains(second) + "|" + list.contains("two") +
                "|" + list[1].contains("two") + "|" + list.contains(list) + "|" + list.contains(list[0]));
            if (first == second && different != second)
            {
                trace("xml branch");
            }
            try
            {
                new XML("<root>");
                trace("bad parse accepted");
            }
            catch (e:TypeError)
            {
                trace("parse-error|" + e.errorID);
            }
        }
    }
}
