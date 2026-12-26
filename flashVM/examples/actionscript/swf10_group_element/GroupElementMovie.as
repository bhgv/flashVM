// Copyright (c) 2026 bhgv
// EN: Compose, edit and query an independent FTE content tree before layout.
// RU: Составить, редактировать и опрашивать независимое дерево FTE до раскладки.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ContentElement;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.GraphicElement;
    import flash.text.engine.GroupElement;
    import flash.text.engine.TextElement;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;


    // EN: Build a tree without rendering or device resources.
    // RU: Построить дерево без отрисовки или ресурсов устройства.
    public final class GroupElementMovie extends MovieClip
    {
        // EN: Return a typed argument vector independent of a group's private storage.
        // RU: Вернуть типизированный вектор, независимый от закрытого хранилища группы.
        private function items(a:ContentElement, b:ContentElement = null):Vector.<ContentElement>
        {
            var result:Vector.<ContentElement> = new Vector.<ContentElement>();
            result.push(a);
            if (b != null)
            {
                result.push(b);
            }
            return result;
        }


        // EN: Trace composition and each edit, including detached object identities.
        // RU: Вывести состав и каждое изменение, включая идентичность отсоединённых объектов.
        public function GroupElementMovie()
        {
            super();
            var format:ElementFormat = new ElementFormat();
            var a:TextElement = new TextElement("ab", format);
            var b:TextElement = new TextElement("cd");
            var picture:GraphicElement = new GraphicElement();
            var input:Vector.<ContentElement> = items(a, b);
            input.push(picture);
            var group:GroupElement = new GroupElement(input);
            input.length = 0;
            trace("class", group is ContentElement, getQualifiedClassName(group),
                getQualifiedSuperclassName(group), group.constructor === GroupElement);
            trace("start", group.elementCount, group.text, group.rawText.length,
                group.rawText.charCodeAt(4), a.groupElement === group,
                group.groupElement === null, group.textBlock === null, group.textBlockBeginIndex);
            trace("index", group.getElementAt(1) === b, group.getElementAtCharIndex(0) === a,
                group.getElementAtCharIndex(4) === picture, group.getElementIndex(picture),
                group.getElementIndex(null));
            var obj:Object = group;
            trace("members", "elementCount" in obj, obj.hasOwnProperty("groupElements"),
                obj.propertyIsEnumerable("elementCount"), obj.groupElements.length);

            // EN: Merge two text leaves, then split the original identity.
            // RU: Слить два текстовых листа, затем разделить исходный объект.
            var merged:TextElement = group.mergeTextElements(0, 2);
            trace("merged", merged === a, group.elementCount, a.text, b.groupElement === null,
                b.text, a.elementFormat === format);
            a.userData = 42;
            var suffix:TextElement = group.splitTextElement(0, 2);
            trace("split", a.text, suffix.text, suffix.elementFormat === format,
                suffix.groupElement === group, suffix.userData === null, a.userData);
            var inner:GroupElement = group.groupElements(0, 2);
            trace("nested", group.elementCount, inner.elementCount, inner.groupElement === group,
                a.groupElement === inner, group.getElementAtCharIndex(2) === inner, group.text);
            suffix.replaceText(0, 2, "XY");
            trace("live", inner.text, group.text);
            group.ungroupElements(0);
            trace("ungroup", group.elementCount, inner.elementCount, inner.groupElement === null,
                suffix.groupElement === group, group.text);

            // EN: Replace half-open range, preserving the returned detached vector.
            // RU: Заменить полуинтервал, сохранив возвращённый вектор отсоединённых элементов.
            var replacement:Vector.<ContentElement> = items(b);
            var removed:Vector.<ContentElement> = group.replaceElements(1, 2, replacement);
            replacement[0] = a;
            trace("replace", group.text, group.getElementAt(1) === b, removed.length,
                removed[0] === suffix, suffix.groupElement === null);
            var tail:Vector.<ContentElement> = group.replaceElements(2, 3, null);
            trace("delete", group.rawText, tail[0] === picture, picture.groupElement === null);
            group.replaceElements(2, 2, items(picture));
            trace("append", group.elementCount, group.rawText.length, picture.groupElement === group);

            // EN: Failed construction does not lock the caller's style or take a child.
            // RU: Неуспешный конструктор не блокирует стиль и не забирает ребёнка.
            var rejectedStyle:ElementFormat = new ElementFormat();
            try
            {
                new GroupElement(items(a), rejectedStyle);
            }
            catch (owned:ArgumentError)
            {
                trace("ctorOwner", rejectedStyle.locked, a.groupElement === group);
            }
            var emptySlot:Vector.<ContentElement> = new Vector.<ContentElement>(1);
            try
            {
                new GroupElement(emptySlot, rejectedStyle);
            }
            catch (nullChild:ArgumentError)
            {
                trace("nullChild", rejectedStyle.locked, group.elementCount);
            }
            var ctor:Class = GroupElement;
            try
            {
                new ctor(new Vector.<Object>());
            }
            catch (wrongVector:TypeError)
            {
                trace("ctorType", wrongVector.errorID);
            }
            try
            {
                obj.setElements(new Vector.<Object>());
            }
            catch (wrongElements:TypeError)
            {
                trace("vectorType", wrongElements.errorID);
            }

            // EN: Invalid ownership, duplicate and self attachment must not edit the tree.
            // RU: Неверный владелец, повтор и самоприсоединение не меняют дерево.
            try
            {
                group.setElements(items(a));
            }
            catch (owner:ArgumentError)
            {
                trace("owner", group.elementCount, a.groupElement === group);
            }
            var free:TextElement = new TextElement("free");
            try
            {
                group.setElements(items(free, free));
            }
            catch (duplicate:ArgumentError)
            {
                trace("duplicate", free.groupElement === null, group.text);
            }
            try
            {
                group.replaceElements(0, 1, items(group));
            }
            catch (self:ArgumentError)
            {
                trace("self", group.getElementAt(0) === a);
            }
            inner = group.groupElements(0, 1);
            try
            {
                inner.setElements(items(group));
            }
            catch (cycle:ArgumentError)
            {
                trace("cycle", a.groupElement === inner, inner.groupElement === group);
            }
            inner.textRotation = "rotate90";
            try
            {
                a.textRotation = "rotate180";
            }
            catch (rotation:ArgumentError)
            {
                trace("rotation", a.textRotation, inner.textRotation);
            }
            try
            {
                group.getElementAtCharIndex(group.rawText.length);
            }
            catch (range:RangeError)
            {
                trace("range", range.errorID);
            }
            try
            {
                group.mergeTextElements(0, 2);
            }
            catch (type:ArgumentError)
            {
                trace("mergeType", group.elementCount);
            }
            group.setElements(null);
            trace("empty", group.elementCount, group.rawText.length, inner.groupElement === null,
                b.groupElement === null, picture.groupElement === null, a.groupElement === inner);
            // EN: An orphan subgroup retains its own children until explicitly cleared.
            // RU: Отсоединённая подгруппа удерживает своих детей до явной очистки.
            inner.setElements(null);
            trace("released", a.groupElement === null, inner.text.length);
        }
    }
}
