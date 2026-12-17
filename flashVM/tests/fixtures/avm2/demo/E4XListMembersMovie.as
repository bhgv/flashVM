/* Copyright (c) 2026 bhgv
 * EN: Verify selectors, copy isolation and singleton delegation on XMLList.
 * RU: Проверить выборки, независимость копий и делегирование методов XMLList.
 */
package demo
{
    import flash.display.MovieClip;

    public class E4XListMembersMovie extends MovieClip
    {
        /* EN: Exercise both list operations and the underlying XML nodes.
         * RU: Проверить операции над списком и лежащими в его основе узлами XML. */
        public function E4XListMembersMovie()
        {
            XML.prettyPrinting = false;
            var tree:XML = <r><row id="a"><x>one</x><group><x>nested</x></group></row><row id="b"><x>two</x></row></r>;
            var rows:XMLList = tree.row;
            selectRows(rows);
            editSingleton(tree.child(1));
            cardinalityErrors(rows);
        }

        /* EN: Select across rows, preserving order and aliases, then edit an independent copy.
         * RU: Выбирать из строк с сохранением порядка и ссылок, затем изменить независимую копию. */
        private function selectRows(rows:XMLList):void
        {
            var keys:XMLList = rows.AS3::attribute("id");
            var first:XMLList = rows.AS3::child(0);
            var children:XMLList = rows.AS3::children();
            var direct:XMLList = rows.AS3::elements("x");
            trace("list-select|" + keys.toXMLString().split("\n").join(",") + "|" +
                rows.AS3::attributes().length() + "|" + first[1] + "|" +
                children[1].localName() + "|" + (first[1] === direct[1]));
            trace("list-deep|" + rows.AS3::descendants("x").toString().split("\n").join(",") + "|" +
                rows.AS3::contains(<row id="b"><x>two</x></row>) + "|" + rows.AS3::contains(<row/>));
            var copied:XMLList = rows.AS3::copy();
            copied[0].@id = "independent";
            copied[0].x[0] = "changed";
            trace("list-copy|" + copied[0].@id + "|" + keys[0] + "|" + copied[0].x + "|" +
                rows[0].x + "|" + (copied[0] === rows[0]));
            var text:XMLList = direct.AS3::text();
            var empty:XMLList = new XMLList();
            trace("list-content|" + XML.length + "|" + XMLList.length + "|" + text.toString() + "|" +
                text.AS3::hasSimpleContent() + "|" + text.AS3::hasComplexContent() + "|" +
                direct.AS3::hasSimpleContent() + "|" + direct.AS3::hasComplexContent() + "|" +
                empty.AS3::hasSimpleContent() + "|" + empty.AS3::hasComplexContent());
        }

        /* EN: Invoke singleton methods and observe mutations through the retained parent.
         * RU: Вызвать методы одноэлементного списка и увидеть изменения через родителя. */
        private function editSingleton(row:XMLList):void
        {
            var original:XML = row[0];
            var left:XML = <left/>;
            var right:XML = <right/>;
            trace("list-edit|" + (row.AS3::appendChild(right) === original) + "|" +
                (row.AS3::prependChild(left) === original) + "|" + row.children().length());
            row.AS3::insertChildBefore(right, <before/>);
            row.AS3::insertChildAfter(left, <after/>);
            row.AS3::replace("x", <center/>);
            trace("list-order|" + original.toXMLString());
            row.AS3::setChildren(<reset>fresh</reset>);
            trace("list-reset|" + original.children().length() + "|" + original.reset);
            var unused:Namespace = new Namespace("q", "urn:unused");
            row.AS3::addNamespace(unused);
            trace("list-ns-add|" + row.AS3::namespace("q").uri + "|" +
                row.AS3::namespaceDeclarations()[0].prefix + "|" +
                (row.AS3::inScopeNamespaces().length > 0));
            row.AS3::removeNamespace(unused);
            trace("list-ns-remove|" + (row.AS3::namespace("q") === undefined) + "|" +
                row.AS3::namespaceDeclarations().length);
            row.AS3::setLocalName("changed");
            trace("list-local|" + row.AS3::localName() + "|" + row.AS3::childIndex() + "|" +
                row.AS3::nodeKind() + "|" + (original.parent().changed[0] === original));
            row.AS3::setName(new QName("renamed"));
            row.AS3::setNamespace(new Namespace("n", "urn:final"));
            trace("list-name|" + row.AS3::name().localName + "|" + row.AS3::name().uri + "|" +
                row.AS3::namespace().prefix + "|" + row.AS3::namespace().uri);
        }

        /* EN: Check both invalid cardinalities and verify that no failed mutation is published.
         * RU: Проверить обе недопустимые длины и отсутствие побочных изменений. */
        private function cardinalityErrors(rows:XMLList):void
        {
            var emptyError:int;
            var multipleError:int;
            try
            {
                new XMLList().AS3::name();
            }
            catch (e:TypeError)
            {
                emptyError = e.errorID;
            }
            try
            {
                rows.AS3::appendChild(<unexpected/>);
            }
            catch (e:TypeError)
            {
                multipleError = e.errorID;
            }
            trace("list-errors|" + emptyError + "|" + multipleError + "|" +
                rows.AS3::descendants("unexpected").length());
        }
    }
}
