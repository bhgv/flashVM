// Copyright (c) 2026 bhgv
// EN: Set up independent text styles and verify their locking contracts.
// RU: Подготовить независимые стили текста и проверить их блокировку.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.utils.getQualifiedClassName;


    // EN: Exercise style state without any device fonts or layout.
    // RU: Проверить состояние стилей без системных шрифтов и раскладки.
    public final class ElementFormatMovie extends MovieClip
    {
        public function ElementFormatMovie()
        {
            super();
            var defaults:ElementFormat = new ElementFormat();
            trace("defaultFont", defaults.fontDescription.fontName,
                defaults.fontDescription.locked, defaults.fontDescription.constructor === FontDescription);
            trace("defaults", defaults.fontSize, defaults.color, defaults.alpha,
                defaults.textRotation, defaults.dominantBaseline, defaults.alignmentBaseline,
                defaults.baselineShift, defaults.kerning, defaults.trackingRight,
                defaults.trackingLeft, defaults.locale, defaults.breakOpportunity,
                defaults.digitCase, defaults.digitWidth, defaults.ligatureLevel,
                defaults.typographicCase, defaults.locked);
            trace("type", getQualifiedClassName(defaults), defaults is ElementFormat,
                defaults.constructor === ElementFormat);
            trace("separate", defaults.fontDescription !== new ElementFormat().fontDescription);

            var face:FontDescription = new FontDescription("Body");
            var style:ElementFormat = new ElementFormat(face, 20, 0x112233, 0.75,
                "rotate90", "ideographicCenter", "roman", -2.5, "off", 1.25, -0.5,
                "ru", "all", "lining", "tabular", "none", "uppercase");
            trace("face", style.fontDescription === face, face.locked);
            trace("explicit", style.fontSize, style.color, style.alpha, style.textRotation,
                style.dominantBaseline, style.alignmentBaseline, style.baselineShift,
                style.kerning, style.trackingRight, style.trackingLeft, style.locale,
                style.breakOpportunity, style.digitCase, style.digitWidth,
                style.ligatureLevel, style.typographicCase);

            // EN: The original request is locked when placed in a style.
            // RU: Исходный запрос блокируется при включении в стиль.
            try
            {
                face.fontName = "Other";
            }
            catch (e:Error)
            {
                trace("faceLocked", face.fontName);
            }
            var other:FontDescription = new FontDescription("Second");
            style.fontDescription = other;
            trace("replacement", style.fontDescription === other, other.locked, face.locked);

            style.alpha = 2;
            trace("alphaHigh", style.alpha);
            style.alpha = -1;
            style.fontSize = 0;
            style.color = uint(0xFFAABBCC);
            trace("numeric", style.alpha, style.fontSize, style.color);

            var dynamicStyle:Object = style;
            dynamicStyle["trackingLeft"] = 2.5;
            trace("dynamic", style.trackingLeft, dynamicStyle.hasOwnProperty("fontDescription"),
                dynamicStyle.propertyIsEnumerable("fontDescription"),
                dynamicStyle.hasOwnProperty("absent"));

            try
            {
                style.fontSize = -1;
            }
            catch (e:ArgumentError)
            {
                trace("sizeError", e.errorID, style.fontSize);
            }
            try
            {
                style.dominantBaseline = "useDominantBaseline";
            }
            catch (e:ArgumentError)
            {
                trace("baselineError", e.errorID, style.dominantBaseline);
            }
            try
            {
                dynamicStyle["kerning"] = "unknown";
            }
            catch (e:ArgumentError)
            {
                trace("selectorError", e.errorID, style.kerning);
            }
            try
            {
                style.locale = null;
            }
            catch (e:TypeError)
            {
                trace("localeError", e.errorID, style.locale);
            }
            try
            {
                dynamicStyle["fontDescription"] = "invalid";
            }
            catch (e:TypeError)
            {
                trace("typeError", e.errorID, style.fontDescription === other);
            }
            try
            {
                style.fontDescription = null;
            }
            catch (e:TypeError)
            {
                trace("nullFont", e.errorID, style.fontDescription === other);
            }

            // EN: Validate all constructor fields before locking an input font.
            // RU: Проверить все поля конструктора до блокировки входного шрифта.
            var rejected:FontDescription = new FontDescription("Rejected");
            try
            {
                new ElementFormat(rejected, -1);
            }
            catch (e:ArgumentError)
            {
                trace("failedConstructor", e.errorID, rejected.locked);
            }

            style.locked = true;
            try
            {
                style.fontSize = 33;
            }
            catch (e:Error)
            {
                trace("styleLocked", style.fontSize);
            }
            try
            {
                style.locked = false;
            }
            catch (e:Error)
            {
                trace("stillLocked", style.locked);
            }
            try
            {
                style.fontDescription = rejected;
            }
            catch (e:Error)
            {
                trace("noSideEffect", rejected.locked);
            }

            var copy:ElementFormat = style.clone();
            trace("clone", copy !== style, copy.locked, copy.fontDescription !== other,
                copy.fontDescription.fontName, copy.fontDescription.locked, copy.fontSize,
                copy.trackingLeft, copy.locale, copy.constructor === ElementFormat);
            copy.fontSize = 15;
            copy.fontDescription = rejected;
            trace("independent", copy.fontSize, rejected.locked, style.fontSize,
                style.fontDescription.fontName);
        }
    }
}
