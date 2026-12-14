// Copyright (c) 2026 bhgv
// EN: Verify E4X settings, retained node kinds, output and namespace declarations.
// RU: Проверить настройки E4X, сохраняемые типы узлов, запись и пространства имён.
package demo
{
    import flash.display.Sprite;

    public class E4XSettingsMovie extends Sprite
    {
        // EN: Run isolated checks and restore the context's XML defaults before returning.
        // RU: Запустить независимые проверки и восстановить настройки XML перед возвратом.
        public function E4XSettingsMovie()
        {
            checkSettings();
            checkNodes();
            checkFormatting();
            checkNamespaces();
            XML.setSettings();
            trace("reset|" + XML.ignoreComments + "|" + XML.ignoreProcessingInstructions +
                "|" + XML.ignoreWhitespace + "|" + XML.prettyPrinting + "|" + XML.prettyIndent);
        }

        // EN: Compare independent settings snapshots, partial updates and direct writes.
        // RU: Сравнить независимые снимки, частичное обновление и прямую запись.
        private function checkSettings():void
        {
            var defaults:Object = XML.defaultSettings();
            trace("defaults|" + defaults.ignoreComments + "|" + defaults.ignoreProcessingInstructions +
                "|" + defaults.ignoreWhitespace + "|" + defaults.prettyPrinting + "|" + defaults.prettyIndent);
            var saved:Object = XML.settings();
            saved.prettyIndent = 7;
            trace("snapshot|" + XML.prettyIndent + "|" + saved.prettyIndent);
            XML.setSettings({ignoreComments:false, ignoreProcessingInstructions:false, prettyIndent:3, prettyPrinting:"false"});
            trace("partial|" + XML.ignoreComments + "|" + XML.ignoreProcessingInstructions + "|" +
                XML.prettyPrinting + "|" + XML.prettyIndent);
            var set:Function = XML.setSettings;
            set(saved);
            trace("bound|" + XML.ignoreComments + "|" + XML.prettyIndent);
            XML.prettyIndent = -1;
            XML.prettyPrinting = false;
            XML.setSettings({ignoreComments:"false", prettyIndent:"9", missing:true});
            trace("typed|" + XML.ignoreComments + "|" + XML.prettyPrinting + "|" + XML.prettyIndent);
            XML.setSettings(null);
            trace("null-reset|" + XML.prettyIndent + "|" + XML.prettyPrinting);
        }

        // EN: Inspect and compare comment and instruction nodes without exposing parser storage.
        // RU: Прочитать и сравнить комментарии и инструкции без доступа к данным парсера.
        private function checkNodes():void
        {
            var source:String = "<r>  hi  <!--mark--><?target one?><?other two?><![CDATA[<raw>]]></r>";
            var ignored:XML = new XML(source);
            XML.ignoreComments = false;
            XML.ignoreProcessingInstructions = false;
            XML.ignoreWhitespace = false;
            XML.prettyPrinting = false;
            var kept:XML = new XML(source);
            var c:XML = kept.comments()[0];
            var pi:XML = kept.processingInstructions("target")[0];
            trace("parse|" + ignored.comments().length() + "|" + ignored.processingInstructions().length() +
                "|" + ignored.text()[0] + "|" + kept.text()[0] + "|" + kept.children().length());
            trace("comment|" + c.nodeKind() + "|" + c.name() + "|" + c.hasSimpleContent() +
                "|" + c.hasComplexContent() + "|" + c.toXMLString() + "|" + c.childIndex());
            trace("pi|" + pi.nodeKind() + "|" + pi.localName() + "|" + pi.name().uri + "|" +
                pi.toXMLString() + "|" + kept.processingInstructions().length() +
                "|" + kept.processingInstructions("absent").length());
            trace("copy|" + (pi.copy() == pi) + "|" + (pi.copy() !== pi) +
                "|" + (new XML("<?target another?>") == pi));
            trace("text|" + kept.toString() + "|" + c.toString());
            var list:XMLList = new XMLList("<a><!--a--></a><b><!--b--><?target?></b>");
            trace("list-nodes|" + list.comments().length() + "|" + list.processingInstructions().length() +
                "|" + list.processingInstructions()[0].toXMLString());
            XML.ignoreComments = true;
            XML.ignoreProcessingInstructions = true;
            trace("retained|" + kept.comments().length() + "|" + kept.processingInstructions().length());
        }

        // EN: Exercise compact and indented output from the same existing tree.
        // RU: Проверить компактный и форматированный вывод одного дерева.
        private function checkFormatting():void
        {
            XML.ignoreWhitespace = true;
            var node:XML = new XML("<root attr='a&#xA;b'><a/><b> &lt;&quot;&apos; </b></root>");
            var list:XMLList = new XMLList("<a/><b/>");
            trace("compact|" + node.toXMLString() + "|" + list.toXMLString().split("\n").join("|"));
            XML.prettyPrinting = true;
            XML.prettyIndent = 3;
            trace("pretty|" + node.toXMLString().split("\n").join("|"));
            trace("pretty-list|" + list.toXMLString().split("\n").join("|"));
            XML.prettyPrinting = false;
        }

        // EN: Check visibility, blocked collisions, unused declaration removal and inherited copies.
        // RU: Проверить видимость, конфликт префикса, удаление необязательных объявлений и их копирование.
        private function checkNamespaces():void
        {
            var root:XML = new XML("<r xmlns:m='urn:items' xmlns:u='urn:unused'>" +
                "<m:item><leaf xmlns:z='urn:inner'/></m:item></r>");
            var items:Namespace = new Namespace("m", "urn:items");
            var child:XML = root.items::item[0];
            trace("namespace-lists|" + root.namespaceDeclarations().length + "|" +
                child.namespaceDeclarations().length + "|" + child.inScopeNamespaces().length);
            var fragment:XML = new XML(child.toXMLString());
            trace("inherited|" + fragment.name().uri + "|" + child.copy().name().uri +
                "|" + child.copy().namespace("u").uri);
            child.addNamespace(new Namespace("v", "urn:added"));
            trace("add|" + child.namespace("v").uri + "|" + child.namespaceDeclarations().length);
            root.addNamespace(new Namespace("m", "urn:clash"));
            root.removeNamespace(items);
            root.removeNamespace(new Namespace("urn:unused"));
            root.removeNamespace(new Namespace("urn:inner"));
            trace("remove|" + child.namespace("m").uri + "|" + (child.namespace("u") === undefined) +
                "|" + (child.leaf[0].namespace("z") === undefined) + "|" + child.namespace("v").uri);
        }
    }
}
