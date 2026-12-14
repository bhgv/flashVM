// Copyright (c) 2026 bhgv
// EN: Verify E4X attribute renaming and insertion through retained selection origins.
// RU: Проверить переименование атрибутов E4X и вставку через сохранённый источник выборки.
package demo
{
    import flash.display.Sprite;

    public class E4XOriginMovie extends Sprite
    {
        // EN: Check both kinds of updates with independent source trees.
        // RU: Проверить оба вида обновлений на независимых исходных деревьях.
        public function E4XOriginMovie()
        {
            XML.prettyPrinting = false;
            renameAttributes();
            appendAttributes();
            resolvePaths();
            appendChildren();
            coercion();
            XML.setSettings();
        }

        // EN: Preserve an attached attribute's identity across local, qualified and namespace edits.
        // RU: Сохранить идентичность атрибута при правках локального имени, полного имени и пространства.
        private function renameAttributes():void
        {
            var root:XML = new XML("<r xmlns:p='urn:original' p:tag='before' p:keep='same'><p:item/></r>");
            var p:Namespace = new Namespace("p", "urn:original");
            var tag:XMLList = root.@p::tag;
            var entry:XML = tag[0];
            tag.setLocalName(new QName(new Namespace("urn:unused"), "renamed"));
            trace("local|" + root.@p::tag.length() + "|" + (root.@p::renamed[0] === entry) + "|" + entry.name().uri);
            var q:Namespace = new Namespace("urn:qualified");
            entry.setName(new QName(q, "other"));
            trace("name|" + (root.@q::other[0] === entry) + "|" + (entry.parent() === root) + "|" + entry.toString());
            var conflict:Namespace = new Namespace("p", "urn:target");
            entry.setNamespace(conflict);
            tag[0] = "after";
            trace("conflict|" + (root.@conflict::other[0] === entry) + "|" + root.@conflict::other +
                "|" + root.namespace("p").uri + "|" + root.@p::keep + "|" + root.p::item.length());
            entry.setNamespace(new Namespace("open", "urn:free"));
            trace("free|" + entry.namespace().prefix + "|" + root.namespace("open").uri);
            try
            {
                entry.setLocalName("1bad");
            }
            catch (err:TypeError)
            {
                trace("invalid|" + err.errorID + "|" + entry.localName());
            }
            var copy:XML = entry.copy();
            copy.setName(new QName(q, "detached"));
            trace("detached|" + copy.localName() + "|" + copy.name().uri + "|" +
                (copy.parent() === undefined) + "|" + entry.localName());
            delete tag[0];
            trace("deleted|" + root.@*::other.length() + "|" + (entry.parent() === undefined));
            var collision:XML = <r one="old" two="displaced" keep="same"/>;
            var first:XML = collision.@one[0];
            var replaced:XML = collision.@two[0];
            first.setLocalName("two");
            trace("replace-name|" + (first === collision.@two[0]) + "|" + (replaced.parent() === undefined) +
                "|" + collision.@two + "|" + collision.attributes()[1].localName());
        }

        // EN: Create attributes through empty named selections and avoid overwriting a new match.
        // RU: Создать атрибуты через пустые именованные выборки и сохранить появившееся совпадение.
        private function appendAttributes():void
        {
            var root:XML = <r/>;
            var direct:XMLList = root.@id;
            direct[5] = "id-one";
            var q:Namespace = new Namespace("urn:attr");
            var method:XMLList = root.attribute(new QName(q, "state"));
            method[0] = new XMLList("<v>one</v><v>two</v>");
            trace("create|" + direct.length() + "|" + root.@id + "|" + (method[0] === root.@q::state[0]) +
                "|" + root.@q::state + "|" + (method.parent() === root));
            var pending:XMLList = root.@late;
            root.@late = "external";
            pending[0] = "ignored";
            trace("present|" + pending.length() + "|" + root.@late);
        }

        // EN: Create missing ancestor chains, reuse a later match, and handle an ambiguous source.
        // RU: Создать недостающую цепочку, повторно использовать появившийся узел и учесть неоднозначный источник.
        private function resolvePaths():void
        {
            var root:XML = <r/>;
            var inner:XMLList = root.child("outer").child("inner");
            inner.value = "written";
            inner.@id = "inner-id";
            trace("path|" + (inner[0] === root.outer.inner[0]) + "|" + root.outer.inner.value + "|" +
                root.outer.inner.@id + "|" + root.outer.length());
            var existing:XMLList = root.late;
            root.appendChild(<late><keep/></late>);
            existing.@mark = "found";
            trace("reuse|" + (existing[0] === root.late[0]) + "|" + root.late.length() + "|" + root.late.@mark);
            var indexed:XMLList = root.a.b.c;
            indexed[0] = "end";
            var nested:XMLList = root.deep.node.@field;
            nested[2] = "linked";
            trace("deep|" + root.a.b.c + "|" + (indexed[0] === root.a.b.c[0]) + "|" + root.deep.node.@field);
            var many:XML = <r><a/><a/></r>;
            var ambiguous:XMLList = many.a.b;
            ambiguous[0] = "unused";
            trace("ambiguous|" + ambiguous.length() + "|" + many.a.b.length());
            try
            {
                ambiguous.@mark = "unused";
            }
            catch (err:TypeError)
            {
                trace("single-parent|" + err.errorID + "|" + many.a.b.length());
            }
            many.a[1].appendChild(<b/>);
            ambiguous.@mark = "unique";
            trace("narrow|" + (ambiguous[0] === many.a[1].b[0]) + "|" + many.a[0].b.length() + "|" + many.a.b.@mark);
        }

        // EN: Extend named child method and wildcard selections without replacing existing siblings.
        // RU: Расширить выборки именованных детей и шаблона, сохранив соседние узлы.
        private function appendChildren():void
        {
            var root:XML = <r><item/><keep/></r>;
            var named:XMLList = root.child("item");
            named[9] = "text";
            var wildcard:XMLList = root.children();
            wildcard[8] = <last/>;
            trace("append|" + named.length() + "|" + (named[1] === root.children()[1]) + "|" +
                wildcard.length() + "|" + (wildcard[3] === root.last[0]) + "|" + root.children()[2].localName());
            var roots:XMLList = new XMLList("<parent/>");
            var elements:XMLList = roots.elements("element");
            elements[0] = "made";
            trace("elements|" + elements.length() + "|" + roots[0].element + "|" + (elements[0].parent() === roots[0]));
        }

        // EN: Re-resolve a source changed during string conversion and discard a failed staged chain.
        // RU: Повторно разрешить изменённый при преобразовании источник и убрать неудавшуюся цепочку.
        private function coercion():void
        {
            var root:XML = <r/>;
            var selection:XMLList = root.late.nested;
            var value:Object = {};
            value.toString = function():String
            {
                root.appendChild(<late><nested/></late>);
                return "dynamic";
            };
            selection.@value = value;
            trace("coerce|" + root.late.length() + "|" + root.late.nested.@value +
                "|" + (selection[0] === root.late.nested[0]));
            var failure:XMLList = root.staged.child;
            value.toString = function():String
            {
                throw new Error("coercion stopped");
            };
            try
            {
                failure.@value = value;
            }
            catch (err:Error)
            {
                trace("coerce-abort|" + root.staged.length() + "|" + failure.length());
            }
        }
    }
}
