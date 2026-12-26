/* Copyright (c) 2026 bhgv
 * EN: The appended gradient fill token is unavailable to SWF 9.
 * RU: Добавленный токен gradient-заливки недоступен SWF 9.
 */
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;

    public class GraphicsGradientDataGateMovie extends MovieClip
    {
        public function GraphicsGradientDataGateMovie()
        {
            super();
            trace("gradient gate", ApplicationDomain.currentDomain.hasDefinition("flash.display.GraphicsGradientFill"));
            try
            {
                getDefinitionByName("flash.display.GraphicsGradientFill");
            }
            catch (e:ReferenceError)
            {
                trace("rejected", e.errorID);
            }
        }
    }
}
