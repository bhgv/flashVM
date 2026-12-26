/* Copyright (c) 2026 bhgv
 * EN: Dynamic stroke class and method names must not be admitted by SWF 9.
 * RU: Динамические имена класса и метода обводки не допускаются SWF 9.
 */
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;

    public class GraphicsStrokeDataGateMovie extends MovieClip
    {
        public function GraphicsStrokeDataGateMovie()
        {
            super();
            trace("stroke gate", ApplicationDomain.currentDomain.hasDefinition("flash.display.GraphicsStroke"),
                ApplicationDomain.currentDomain.hasDefinition("flash.display.IGraphicsStroke"));
            trace("method gate", graphics.hasOwnProperty("lineBitmapStyle"));
            try
            {
                getDefinitionByName("flash.display.GraphicsStroke");
            }
            catch (e:ReferenceError)
            {
                trace("rejected", e.errorID);
            }
        }
    }
}
