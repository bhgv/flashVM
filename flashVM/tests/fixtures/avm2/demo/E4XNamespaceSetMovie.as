// Copyright (c) 2026 bhgv
// Check E4X name sets for XML and XMLList. / Проверить наборы имён E4X для XML и XMLList.
package demo {
    import flash.display.MovieClip;
    public class E4XNamespaceSetMovie extends MovieClip {
        // EN: Use a runtime local name. / RU: Передать локальное имя при выполнении.
        public function E4XNamespaceSetMovie() {
            new Query().run("item");
            checkText();
        }

        // EN: Check text and processing-instruction preservation. / RU: Проверить сохранение текста и инструкций.
        private function checkText():void {
            var root:XML = <root/>;
            root.appendChild("   ");
            root.appendChild("\t ");
            var source:XML = root.copy();
            trace(root.children().normalize().length(), source.normalize().children().length());
            XML.ignoreProcessingInstructions = false;
            var instruction:XML = new XML("<? processing instruction! ?>");
            trace(instruction.localName(), instruction.toXMLString());
            XML.ignoreProcessingInstructions = true;
        }
    }
}
namespace a = "urn:a";
namespace b = "urn:b";
class Query {
    use namespace a;
    use namespace b;
    // EN: Query the same name in several namespaces. / RU: Найти имя в нескольких пространствах.
    public function run(key:String):void {
        default xml namespace = "urn:d";
        var root:XML = <root xmlns="urn:d" xmlns:a="urn:a" xmlns:b="urn:b" xmlns:c="urn:c"><a:item>A</a:item><b:item>B</b:item><c:item>C</c:item><item>D</item><item xmlns="">E</item></root>;
        trace(root.item.length(), root[key].length());
        var matches:XMLList = root[key];
        trace(matches[0].toString() + matches[1].toString() + matches[2].toString() + matches[3].toString());
        var parents:XMLList = root + root.copy();
        trace(parents[key].length());
        trace(root.a::item.length() + "|" + root.b::item.length());
        delete root[key];
        trace(root.children().length() + "|" + root.children()[0].toString());
        root[key] = "new";
        trace(root[key][0].namespace().uri + "|" + root[key][0]);
        var attributes:XML = <root xmlns:a="urn:a" xmlns:b="urn:b" xmlns:c="urn:c" a:code="A" b:code="B" c:code="C" code="E"/>;
        var nested:XML = <wrapper>{attributes}</wrapper>;
        trace(attributes.@code.length(), nested..@code.length());
        trace("item" in root, "missing" in root, 0 in root[key], 1 in root[key]);
    }
}
