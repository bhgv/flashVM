// Copyright (c) 2026 bhgv
// EN: Prepare an independent style for a second label.
// RU: Подготовить независимое начертание для второй надписи.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.FontDescription;
    import flash.text.engine.FontLookup;
    import flash.text.engine.FontWeight;
    import flash.utils.getQualifiedClassName;


    // EN: This example needs neither a device font nor an embedded font.
    // RU: Для примера не нужны системные или встроенные шрифты.
    public final class FontRequestMovie extends MovieClip
    {
        public function FontRequestMovie()
        {
            super();
            var label:FontDescription = new FontDescription();
            trace("defaults", label.fontName, label.fontWeight, label.fontPosture,
                label.fontLookup, label.renderingMode, label.cffHinting, label.locked);
            trace("type", getQualifiedClassName(label), label is FontDescription,
                label.constructor === FontDescription);
            label.fontName = "Заголовок";
            label.fontLookup = FontLookup.EMBEDDED_CFF;
            label.locked = true;

            // EN: Rejected edits preserve the original request.
            // RU: Отклонённые изменения сохраняют исходный запрос.
            try
            {
                label.fontWeight = FontWeight.BOLD;
            }
            catch (e:Error)
            {
                trace("locked", label.fontWeight);
            }
            try
            {
                label.locked = false;
            }
            catch (e:Error)
            {
                trace("still", label.locked);
            }

            var copy:FontDescription = label.clone();
            copy.fontWeight = FontWeight.BOLD;
            copy.fontPosture = "italic";
            copy.renderingMode = "normal";
            copy.cffHinting = "none";
            trace("copy", copy !== label, copy.locked, copy.fontName, copy.fontLookup,
                copy.fontWeight, copy.fontPosture, copy.renderingMode, copy.cffHinting);
            trace("source", label.fontWeight, label.renderingMode, label.cffHinting);
            trace("absent", FontDescription.isFontCompatible(copy.fontName,
                copy.fontWeight, copy.fontPosture));

            // EN: Dynamic and typed writes use the same validated slots.
            // RU: Динамическая и типизированная запись используют одни поля.
            var dynamicCopy:Object = copy;
            trace("own", dynamicCopy.hasOwnProperty("fontName"),
                dynamicCopy.propertyIsEnumerable("fontName"));
            try
            {
                dynamicCopy["fontWeight"] = "italic";
            }
            catch (e:ArgumentError)
            {
                trace("invalid", e.errorID, copy.fontWeight);
            }
            try
            {
                new FontDescription("A", "normal", "normal", "embedded");
            }
            catch (e:ArgumentError)
            {
                trace("lookup", e.errorID);
            }
            try
            {
                FontDescription.isFontCompatible("A", "normal", "bold");
            }
            catch (e:ArgumentError)
            {
                trace("posture", e.errorID);
            }
        }
    }
}
