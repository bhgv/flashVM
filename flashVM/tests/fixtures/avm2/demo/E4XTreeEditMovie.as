// Copyright (c) 2026 bhgv
// EN: Exercise ordered XML edits, expanded names and numeric XMLList changes.
// RU: Проверить порядок правок XML, полные имена и числовые операции XMLList.
package demo
{
    import flash.display.Sprite;

    public class E4XTreeEditMovie extends Sprite
    {
        // EN: Run each family against a separate tree using compact output.
        // RU: Проверить каждую группу на отдельном дереве с компактным выводом.
        public function E4XTreeEditMovie()
        {
            XML.prettyPrinting = false;
            order();
            labels();
            listEdits();
            normalizeText();
            observeEdits();
            XML.setSettings();
        }

        // EN: Verify callback identity, event payloads, bubbling order and unregistration.
        // RU: Проверить идентичность обработчика, данные события, порядок и отмену регистрации.
        private function observeEdits():void
        {
            var root:XML = <r><a n="old"><e/>previous</a></r>;
            var a:XML = root.a[0];
            trace("observe default", a.notification() === null);
            root.setNotification(notice);
            a.setNotification(notice);
            trace("observe registered", a.notification() === notice, root.copy().notification() === null);
            a.appendChild(<b/>);
            a.replace(0, <d/>);
            a.@n = "new";
            a.@m = "added";
            delete a.@n;
            a.x = "text";
            a.x = "changed";
            delete a.x;
            a.d[0].setLocalName("renamed");
            a.setNotification(null);
            trace("observe removed", a.notification() === null, root.notification() === notice);
            a.appendChild(<out/>);
            try
            {
                var list:Object = root.a;
                list.notification();
            }
            catch (nonCallable:TypeError)
            {
                trace("observe list", nonCallable.errorID);
            }
        }

        private function notice(current:XML, command:String, target:XML, value:*, detail:*):void
        {
            trace("observe", current.localName(), command, target.localName(), label(value), label(detail));
        }

        private function label(value:*):String
        {
            if (value is XML)
            {
                return value.nodeKind() == "element" ? value.localName() : String(value);
            }
            return String(value);
        }

        // EN: Check insertion anchors, identity, raw SWF 9 markup and rejected cycles.
        // RU: Проверить опорные узлы, идентичность, разметку SWF 9 и отклонение циклов.
        private function order():void
        {
            var r:XML = <r><a/><c/></r>;
            var b:XML = <b/>;
            trace("insert|" + (r.insertChildBefore(r.c, b) === r) + "|" + (b.parent() === r) +
                "|" + (r.b[0] === b) + "|" + r.toXMLString());
            r.insertChildAfter(r.b[0], new XMLList("<one/><two/>"));
            r.insertChildAfter(null, <front/>);
            r.insertChildBefore(null, <end/>);
            r.prependChild(<zero/>);
            r.appendChild("<last/>");
            trace("order|" + r.toXMLString());
            trace("missing-anchor|" + (r.insertChildBefore(<foreign/>, <oops/>) === undefined) +
                "|" + r.oops.length());
            try
            {
                r.a[0].appendChild(r);
            }
            catch (err:TypeError)
            {
                trace("cycle|" + err.errorID + "|" + r.a[0].children().length());
            }

            var z:XML = <r><a/><keep/><a/></r>;
            var put:XML = <edited/>;
            z.replace("a", put);
            z.replace("absent", <oops/>);
            z.replace(1, new XMLList("<x/><y/>"));
            trace("replace|" + z.toXMLString() + "|" + (z.edited[0] !== put) + "|" +
                (z.edited[0].parent() === z));
            z.setChildren("<literal>&");
            trace("set-children|" + z.toXMLString() + "|" + z.children().length());
        }

        // EN: Change a label in place and preserve descendant names and bound prefixes.
        // RU: Изменить имя на месте, сохранив имена потомков и связанные префиксы.
        private function labels():void
        {
            var r:XML = new XML("<root xmlns='urn:d' xmlns:p='urn:p'><p:old/><inner/></root>");
            var p:Namespace = new Namespace("p", "urn:p");
            var child:XML = r.p::old[0];
            child.setLocalName(new QName(new Namespace("urn:ignore"), "renamed"));
            trace("local|" + child.localName() + "|" + child.name().uri + "|" + (r.p::renamed[0] === child));
            child.setName(new QName(new Namespace("urn:added"), "qualified"));
            trace("name|" + child.localName() + "|" + child.name().uri + "|" + (child.parent() === r));
            child.setNamespace(new Namespace("fresh", "urn:fresh"));
            trace("set-namespace|" + child.namespace().prefix + "|" + child.name().uri);
            r.setNamespace("");
            trace("defaults|" + r.name().uri + "|" + r.children()[1].name().uri +
                "|" + (new XML(r.toXMLString())).children()[1].name().uri);
            var prior:Object = XML.settings();
            XML.ignoreProcessingInstructions = false;
            var instruction:XML = new XML("<?old data?>");
            instruction.setName(new QName(p, "next"));
            trace("instruction|" + instruction.name().uri + "|" + instruction.toXMLString());
            XML.setSettings(prior);
            try
            {
                child.setLocalName("1illegal");
            }
            catch (err:TypeError)
            {
                trace("bad-name|" + err.errorID + "|" + child.localName());
            }
        }

        // EN: Compare list order and selected parent edges before and after indexed edits.
        // RU: Сравнить порядок списка и связи выбранных узлов до и после индексной правки.
        private function listEdits():void
        {
            var r:XML = <r><one/><two/><three/></r>;
            var list:XMLList = r.children();
            var deleted:XML = list[1];
            trace("delete|" + (delete list[1]) + "|" + list.length() + "|" + r.toXMLString() +
                "|" + (deleted.parent() === undefined));
            list[1] = "written";
            trace("indexed-text|" + r.toXMLString() + "|" + (list[1] === r.three[0]));
            list[0] = new XMLList("<a/><b/>");
            trace("indexed-list|" + list.length() + "|" + r.toXMLString() + "|" + (list[1] === r.b[0]));
            trace("properties|" + r.hasOwnProperty("a") + "|" + list.hasOwnProperty(2) +
                "|" + list.propertyIsEnumerable("01") + "|" + r.propertyIsEnumerable(0) +
                "|" + (list.valueOf() === list));
            var detached:XMLList = new XMLList("<only/>");
            detached[9] = <appended/>;
            trace("detached|" + detached.length() + "|" + detached[1].localName() + "|" + (delete detached[9]));
        }

        // EN: Merge text and CDATA in-place and clear whitespace-only child runs.
        // RU: Объединить текст и CDATA на месте и убрать пробельные дочерние фрагменты.
        private function normalizeText():void
        {
            XML.ignoreWhitespace = false;
            var r:XML = new XML("<r>left<![CDATA[+]]>right<a> one<![CDATA[two]]></a><b>   </b></r>");
            var first:XML = r.text()[0];
            var normalized:XML = r.normalize();
            trace("normalize|" + (normalized === r) + "|" + (first === r.text()[0]) +
                "|" + r.text().length() + "|" + r.a[0].text().length() + "|" + r.b[0].children().length() +
                "|" + r.toXMLString());
        }
    }
}
