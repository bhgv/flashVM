/* Copyright (c) 2026 bhgv
 * EN: Verify reflective GraphicsPath rejection by a SWF 9 domain.
 * RU: Проверить запрет рефлективного GraphicsPath в домене SWF 9.
 */
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;

    public class GraphicsPathObjectGateMovie extends MovieClip
    {
        public function GraphicsPathObjectGateMovie()
        {
            super();
            trace("defined", ApplicationDomain.currentDomain.hasDefinition("flash.display.GraphicsPath"));
            try
            {
                getDefinitionByName("flash.display.GraphicsPath");
            }
            catch (e:ReferenceError)
            {
                trace("rejected", e.errorID);
            }
        }
    }
}
