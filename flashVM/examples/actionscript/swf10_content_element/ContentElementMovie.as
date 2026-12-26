// Copyright (c) 2026 bhgv
// EN: Prepare independent FTE content leaves and edit counted Unicode.
// RU: Подготовить независимые листья FTE и редактировать Unicode с длиной.
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.events.EventDispatcher;
    import flash.text.engine.ContentElement;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.GraphicElement;
    import flash.text.engine.TextElement;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;


    // EN: Exercise content without a layout engine or device font.
    // RU: Проверить содержимое без раскладки и системного шрифта.
    public final class ContentElementMovie extends MovieClip
    {
        // EN: The caller owns the movie; native style and graphic references
        // live through the managed content elements. Trace every key contract.
        // RU: Фильм принадлежит вызывающему; стиль и графика удерживаются
        // управляемыми элементами. Вывести ключевые результаты.
        public function ContentElementMovie()
        {
            super();
            var plain:TextElement = new TextElement();
            var leaf:ContentElement = plain;
            trace("default", leaf.text === null, leaf.rawText === null,
                leaf.elementFormat === null, leaf.eventMirror === null, leaf.textRotation,
                leaf.userData === null, leaf.groupElement === null, leaf.textBlock === null,
                leaf.textBlockBeginIndex);
            trace("class", getQualifiedClassName(leaf), getQualifiedSuperclassName(leaf),
                leaf is ContentElement, leaf is TextElement, leaf.constructor === TextElement);

            var abstractClass:Class = ContentElement;
            try
            {
                new abstractClass();
            }
            catch (e:ArgumentError)
            {
                trace("abstract", e.errorID);
            }

            // EN: Adopt and lock the selected style, keep the same event mirror.
            // RU: Принять и блокировать выбранный стиль, удержать тот же диспетчер.
            var style:ElementFormat = new ElementFormat(null, 19);
            var events:EventDispatcher = new EventDispatcher();
            plain = new TextElement("A\uD83D\uDE00B\u0000C", style, events, "rotate90");
            leaf = plain;
            trace("adopted", style.locked, leaf.elementFormat === style, leaf.eventMirror === events,
                leaf.textRotation, leaf.text.length, leaf.text.charCodeAt(4));
            plain.replaceText(1, 3, "Я");
            trace("edit", leaf.text.length, leaf.text.charCodeAt(1), leaf.text.charCodeAt(3));
            plain.replaceText(0, 1, null);
            plain.replaceText(leaf.text.length, leaf.text.length, "!");
            trace("deleteAppend", leaf.text.length, leaf.text.charCodeAt(0), leaf.text.charCodeAt(4));

            var old:String = leaf.rawText;
            try
            {
                plain.replaceText(4, 2, "wrong");
            }
            catch (e:RangeError)
            {
                trace("reverse", e.errorID, old === leaf.rawText);
            }
            try
            {
                plain.replaceText(-1, 0, "wrong");
            }
            catch (e:RangeError)
            {
                trace("negative", e.errorID, old === leaf.rawText);
            }
            try
            {
                plain.replaceText(0, 100, "wrong");
            }
            catch (e:RangeError)
            {
                trace("pastEnd", e.errorID, old === leaf.rawText);
            }

            plain.text = "A\uD83D\uDE00B";
            plain.replaceText(2, 3, null); // EN/RU: Keep the high surrogate / Сохранить старший суррогат.
            trace("surrogate", leaf.text.length, leaf.text.charCodeAt(1), leaf.text.charCodeAt(2));
            plain.text = null;
            plain.replaceText(0, 0, "новый");
            trace("emptyInsert", leaf.text);
            // EN: Take the exact marker from a graphic, independently of ASC escapes.
            // RU: Получить точный маркер из графики независимо от escape ASC.
            plain.text = "a" + new GraphicElement().rawText + "b";
            trace("marker", leaf.rawText.length, leaf.text, ContentElement.GRAPHIC_ELEMENT);

            // EN: A rejected constructor does not lock the caller's style.
            // RU: Отказ конструктора не блокирует стиль вызывающего.
            var rejected:ElementFormat = new ElementFormat();
            try
            {
                new TextElement("bad", rejected, null, "auto");
            }
            catch (e:ArgumentError)
            {
                trace("badRotation", e.errorID, rejected.locked);
            }
            try
            {
                leaf.textRotation = "auto";
            }
            catch (e:ArgumentError)
            {
                trace("unchangedRotation", e.errorID, leaf.textRotation);
            }
            leaf.elementFormat = rejected;
            leaf.userData = {name:"owned"};
            var dynamicLeaf:Object = leaf;
            trace("replacement", style.locked, rejected.locked, leaf.elementFormat === rejected,
                leaf.userData.name, dynamicLeaf.hasOwnProperty("rawText"),
                dynamicLeaf.hasOwnProperty("replaceText"), dynamicLeaf.propertyIsEnumerable("text"));
            try
            {
                dynamicLeaf["rawText"] = "bad";
            }
            catch (e:ReferenceError)
            {
                trace("readOnly", e.errorID, leaf.text);
            }
            try
            {
                dynamicLeaf["eventMirror"] = "bad";
            }
            catch (e:TypeError)
            {
                trace("badMirror", e.errorID, leaf.eventMirror === events);
            }
            leaf.eventMirror = null;
            leaf.elementFormat = null;

            // EN: Reserve space for a graphic, without reparenting or resizing it.
            // RU: Зарезервировать место под графику без перепривязки и масштабирования.
            var shape:Shape = new Shape();
            shape.name = "picture";
            shape.scaleX = 2;
            shape.scaleY = 3;
            var image:GraphicElement = new GraphicElement(shape, 35, 18, style);
            trace("graphic", image is ContentElement, image.graphic === shape,
                image.elementWidth, image.elementHeight, image.rawText.charCodeAt(0),
                image.text.length, image.elementFormat === style);
            image.elementWidth = 21;
            image.elementHeight = 16;
            trace("reserve", image.elementWidth, image.elementHeight, shape.scaleX, shape.scaleY,
                shape.parent === null, shape.name);
            var defaultGraphic:GraphicElement = new GraphicElement();
            trace("graphicDefault", defaultGraphic.graphic === null, defaultGraphic.elementWidth,
                defaultGraphic.elementHeight, defaultGraphic.rawText.charCodeAt(0), defaultGraphic.text.length);
            image.graphic = null;
            trace("detach", image.graphic === null, image.rawText.charCodeAt(0));

            // EN: A typed vector will become the input of a future GroupElement.
            // RU: Типизированный вектор станет входом будущего GroupElement.
            var elements:Vector.<ContentElement> = new Vector.<ContentElement>(1);
            trace("emptySlot", elements[0] === null);
            elements[0] = leaf;
            elements.push(image);
            trace("vector", elements.length, elements[0] === leaf, elements[1] === image);
            var dynamicVector:Object = elements;
            try
            {
                dynamicVector[0] = shape;
            }
            catch (e:TypeError)
            {
                trace("vectorType", e.errorID, elements[0] === leaf);
            }
            trace("cleared", leaf.eventMirror === null, leaf.elementFormat === null);
        }
    }
}
