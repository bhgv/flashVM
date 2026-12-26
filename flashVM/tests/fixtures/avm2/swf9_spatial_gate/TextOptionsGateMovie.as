// Copyright (c) 2026 bhgv
// EN: Check both ends of the FTE class range in an older movie.
// RU: Проверить обе границы диапазона классов FTE в старом фильме.
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;


    // EN: No static dependency on the newer package.
    // RU: Статической зависимости от нового пакета нет.
    public final class TextOptionsGateMovie extends MovieClip
    {
        // EN: Probe, then try resolving a missing definition.
        // RU: Проверить наличие, затем запросить отсутствующий класс.
        public function TextOptionsGateMovie()
        {
            super();
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            trace("gate", domain.hasDefinition("flash.text.engine.BreakOpportunity"),
                domain.hasDefinition("flash.text.engine.TypographicCase"),
                domain.hasDefinition("flash.text.engine.FontDescription"),
                domain.hasDefinition("flash.text.engine.ElementFormat"),
                domain.hasDefinition("flash.text.engine.ContentElement"),
                domain.hasDefinition("flash.text.engine.TextElement"),
                domain.hasDefinition("flash.text.engine.GraphicElement"),
                domain.hasDefinition("flash.text.engine.FontMetrics"),
                domain.hasDefinition("flash.text.engine.GroupElement"),
                domain.hasDefinition("flash.text.engine.TextBlock"),
                domain.hasDefinition("flash.text.engine.TabStop"),
                domain.hasDefinition("flash.text.engine.TextJustifier"),
                domain.hasDefinition("flash.text.engine.SpaceJustifier"),
                domain.hasDefinition("flash.text.engine.EastAsianJustifier"),
                domain.hasDefinition("flash.text.engine.TextLine"));
            try
            {
                getDefinitionByName("flash.text.engine::FontLookup");
            }
            catch (error:ReferenceError)
            {
                trace("absent", error.errorID);
            }
        }
    }
}
