/* Copyright (c) 2026 bhgv
 * EN: The appended bitmap fill token is unavailable to SWF 9.
 * RU: Добавленный токен bitmap-заливки недоступен SWF 9.
 */
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;

    public class GraphicsBitmapDataGateMovie extends MovieClip
    {
        public function GraphicsBitmapDataGateMovie()
        {
            super();
            trace("bitmap gate", ApplicationDomain.currentDomain.hasDefinition("flash.display.GraphicsBitmapFill"));
            try
            {
                getDefinitionByName("flash.display.GraphicsBitmapFill");
            }
            catch (e:ReferenceError)
            {
                trace("rejected", e.errorID);
            }
        }
    }
}
