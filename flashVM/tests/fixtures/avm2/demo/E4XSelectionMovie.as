// Copyright (c) 2026 bhgv
// EN: Exercise retained E4X attributes, list edits and text normalization.
// RU: Проверить удерживаемые атрибуты E4X, правки списка и нормализацию текста.
package demo
{
    import flash.display.Sprite;

    public class E4XSelectionMovie extends Sprite
    {
        // EN: Run each family against an independent tree with compact serialization.
        // RU: Проверить каждую группу на отдельном дереве с компактной записью.
        public function E4XSelectionMovie()
        {
            XML.prettyPrinting = false;
            attributes();
            removeNamed();
            extendSelection();
            normalizeSelection();
            XML.setSettings();
        }

        // EN: Retain an attribute across direct and indexed writes, deletion and recreation.
        // RU: Удержать атрибут при прямой и индексной записи, удалении и повторном создании.
        private function attributes():void
        {
            var r:XML = new XML("<r xmlns:p='urn:p'><a p:id='old'/></r>");
            var p:Namespace = new Namespace("p", "urn:p");
            var node:XML = r.a[0];
            var picked:XMLList = r..@p::id;
            var item:XML = picked[0];
            var copy:XML = item.copy();
            trace("identity|" + (item === node.@p::id[0]) + "|" + (picked.parent() === node) + "|" + item.childIndex());
            node.@p::id = new XMLList("<a>one</a><a>two</a>");
            trace("named|" + item.toString() + "|" + copy.toString() + "|" + (copy.parent() === undefined));
            picked[0] = "next";
            trace("indexed|" + node.@p::id.toString() + "|" + (picked[0] === item) + "|" + item.name().uri);
            delete picked[0];
            trace("removed|" + picked.length() + "|" + node.@p::id.length() + "|" +
                (item.parent() === undefined) + "|" + item.toString());
            node.@p::id = "recreated";
            trace("recreated|" + (node.@p::id[0] !== item) + "|" + item.toString());
            delete node.@*;
            trace("declarations|" + node.@*.length() + "|" + node.namespace("p").uri);
        }

        // EN: Remove named children and attributes from every list entry without removing other names.
        // RU: Удалить именованных детей и атрибуты каждой записи, сохранив прочие имена.
        private function removeNamed():void
        {
            var root:XML = <r><row mark="1"><cut/><hold/></row><row mark="2"><cut/><hold/></row></r>;
            var rows:XMLList = root.row;
            var removed:XML = rows.cut[0];
            var attribute:XML = rows.@mark[1];
            trace("bulk|" + (delete rows.cut) + "|" + (delete rows.@mark) + "|" + rows.cut.length() + "|" +
                rows.hold.length() + "|" + rows.@mark.length() + "|" + (removed.parent() === undefined) +
                "|" + (attribute.parent() === undefined));
            var empty:XMLList = root.absent;
            trace("empty|" + (delete empty.cut) + "|" + (delete empty.@mark));
            try
            {
                rows.hold = "ambiguous";
            }
            catch (err:TypeError)
            {
                trace("assignment|" + err.errorID + "|" + rows.hold.length());
            }
        }

        // EN: Append after the last selected child and preserve an empty selection's expanded name.
        // RU: Дописать после последнего выбранного ребёнка и сохранить полное имя пустой выборки.
        private function extendSelection():void
        {
            var root:XML = <r><a/><hold/></r>;
            var items:XMLList = root.a;
            items[99] = "<raw>";
            items[2] = new XMLList("<b/><c/>");
            trace("append|" + items.length() + "|" + (items[1] === root.a[1]) + "|" + root.toXMLString());
            var n:Namespace = new Namespace("urn:target");
            var absent:XMLList = root.n::missing;
            absent[0] = "fresh";
            trace("origin|" + absent.length() + "|" + absent[0].name().uri + "|" +
                (absent[0] === root.n::missing[0]) + "|" + absent.toString());
            var ambiguous:XMLList = (<r><a/><a/></r>).a.b;
            ambiguous[0] = "ignored";
            trace("no-parent|" + ambiguous.length());
        }

        // EN: Merge text in selection order, detach consumed entries and preserve whitespace in a list.
        // RU: Объединить текст по порядку выборки, отсоединить поглощённые узлы и сохранить пробелы списка.
        private function normalizeSelection():void
        {
            XML.ignoreWhitespace = false;
            var root:XML = new XML("<r>left<![CDATA[+]]><keep/>right</r>");
            var text:XMLList = root.text();
            var first:XML = text[0];
            var last:XML = text[2];
            trace("normalized|" + (text.normalize() === text) + "|" + text.length() + "|" +
                (text[0] === first) + "|" + (last.parent() === undefined) + "|" + root.toXMLString());
            var detached:XMLList = new XMLList();
            detached[0] = new XML("");
            detached[1] = <keep/>;
            detached[2] = new XML(" ");
            detached.normalize();
            trace("normalized-entries|" + detached.length() + "|" + detached[0].localName() +
                "|[" + detached[1].toString() + "]");
        }
    }
}
