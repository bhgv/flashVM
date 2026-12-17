/* Copyright (c) 2026 bhgv
 * EN: Check typed legacy XML declarations, namespaces and mutable tree relationships.
 * RU: Проверить объявления, пространства имён и изменение связей типизированного дерева XML.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.xml.XMLDocument;
    import flash.xml.XMLNode;

    public class Player9XMLTreeMovie extends MovieClip
    {
        /* EN/RU: Exercise the document constructor and public tree API. / Проверить конструктор и API дерева. */
        public function Player9XMLTreeMovie()
        {
            var doc:XMLDocument = new XMLDocument("<?xml version='1.0'?><!DOCTYPE root><root/>");
            trace("declarations", doc.xmlDecl.indexOf("version") > 0, doc.docTypeDecl,
                doc.toString().indexOf(doc.xmlDecl + doc.docTypeDecl) === 0);
            doc.xmlDecl = "<?xml version=\"1.0\"?>";
            doc.docTypeDecl = null;
            trace("decl-edit", doc.toString().indexOf(doc.xmlDecl + "<root") === 0);
            doc.ignoreWhite = true;
            doc.parseXML("<root xmlns='default' xmlns:p='outer'> <branch xmlns:p='inner'>" +
                "<p:leaf flag='yes'/> </branch><p:other id='key'/></root>");
            var root:XMLNode = doc.firstChild;
            var branch:XMLNode = root.firstChild;
            var leaf:XMLNode = branch.firstChild;
            trace("names", root.nodeType, root.prefix.length, root.namespaceURI, leaf.nodeName,
                leaf.prefix, leaf.localName, leaf.namespaceURI, root.lastChild.namespaceURI);
            trace("bindings", leaf.getNamespaceForPrefix("p"), leaf.getNamespaceForPrefix(""),
                leaf.getNamespaceForPrefix("absent") === null, leaf.getPrefixForNamespace("inner"),
                leaf.getPrefixForNamespace("default").length, leaf.getPrefixForNamespace("missing") === null);
            trace("reset", doc.xmlDecl === null, doc.docTypeDecl === null, doc.idMap.key === root.lastChild,
                branch.childNodes.length, leaf.attributes.flag);
            branch.insertBefore(doc.createElement("new"), leaf);
            edit(doc, branch, leaf, root.lastChild);
        }

        /* EN/RU: Verify ordered insertion, mutation, cloning and moving. / Проверить вставку, изменение, копию и перенос. */
        private function edit(doc:XMLDocument, branch:XMLNode, leaf:XMLNode, other:XMLNode):void
        {
            var first:XMLNode = branch.firstChild;
            trace("links", branch.hasChildNodes(), first.nodeName, branch.lastChild === leaf,
                first.previousSibling === null, first.nextSibling === leaf,
                leaf.previousSibling === first, leaf.nextSibling === null);
            var text:XMLNode = doc.createTextNode("A & B");
            leaf.appendChild(text);
            trace("text", text.nodeType, text.nodeName === null, text.nodeValue, leaf.nodeValue === null);
            text.nodeValue = "R < S";
            leaf.nodeName = "p:renamed";
            leaf.attributes = {value:"a&b"};
            trace("edited", leaf.localName, leaf.attributes.value, text.nodeValue,
                leaf.toString().indexOf("a&amp;b") > 0, leaf.toString().indexOf("R &lt; S") > 0);
            var shallow:XMLNode = leaf.cloneNode(false);
            var deep:XMLNode = leaf.cloneNode(true);
            deep.firstChild.nodeValue = "changed";
            shallow.attributes.value = "copy";
            trace("copies", shallow.parentNode === null, shallow.firstChild === null, shallow.lastChild === null,
                !shallow.hasChildNodes(), deep.firstChild.parentNode === deep, deep.firstChild !== text,
                text.nodeValue, leaf.attributes.value);
            other.insertBefore(first, leaf);
            trace("invalid-sibling", first.parentNode === branch, !other.hasChildNodes());
            other.appendChild(leaf);
            trace("moved", other.firstChild === leaf, branch.lastChild === first, first.nextSibling === null,
                leaf.parentNode === other, leaf.namespaceURI);
            leaf.removeNode();
            trace("removed", leaf.parentNode === null, leaf.previousSibling === null,
                leaf.nextSibling === null, !other.hasChildNodes(), other.childNodes.length);
        }
    }
}
