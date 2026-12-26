/* Copyright (c) 2026 bhgv
 * EN: Reflective graphics-data names remain unavailable in SWF 9.
 * RU: Рефлективные имена graphics-data остаются недоступны в SWF 9.
 */
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;

    public class GraphicsDataGateMovie extends MovieClip
    {
        public function GraphicsDataGateMovie()
        {
            super();
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            trace("classes", domain.hasDefinition("flash.display.GraphicsTrianglePath"),
                domain.hasDefinition("flash.display.GraphicsSolidFill"),
                domain.hasDefinition("flash.display.GraphicsEndFill"));
            trace("interfaces", domain.hasDefinition("flash.display.IGraphicsData"),
                domain.hasDefinition("flash.display.IGraphicsPath"),
                domain.hasDefinition("flash.display.IGraphicsFill"));
            try
            {
                getDefinitionByName("flash.display.IGraphicsData");
            }
            catch (e:ReferenceError)
            {
                trace("rejected", e.errorID);
            }
        }
    }
}
