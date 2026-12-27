/* Copyright (c) 2026 bhgv
 * EN: Check that the SWF 10 Shader paint API is hidden in SWF 9.
 * RU: Проверить недоступность Shader-стилей SWF 10 из SWF 9.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;


    public final class GraphicsShaderGateMovie extends MovieClip
    {
        // EN: Reflect the class and access methods through a dynamic reference.
        // RU: Проверить класс рефлексией и методы динамической ссылкой.
        public function GraphicsShaderGateMovie()
        {
            super();
            trace("shader fill gate", ApplicationDomain.currentDomain.hasDefinition("flash.display.GraphicsShaderFill"));
            try
            {
                getDefinitionByName("flash.display::GraphicsShaderFill");
                trace("unexpected class");
            }
            catch (error:ReferenceError)
            {
                trace("class rejected", error.errorID);
            }
            var graphics:Object = new Shape().graphics;
            trace("methods", "beginShaderFill" in graphics, "lineShaderStyle" in graphics,
                graphics.hasOwnProperty("beginShaderFill"), graphics.hasOwnProperty("lineShaderStyle"));
            try
            {
                var bound:Function = graphics["beginShaderFill"];
            }
            catch (read:ReferenceError)
            {
                trace("read rejected", read.errorID);
            }
            try
            {
                graphics.beginShaderFill(null);
                trace("unexpected fill");
            }
            catch (fill:ReferenceError)
            {
                trace("fill rejected", fill.errorID);
            }
            try
            {
                graphics["lineShaderStyle"](null);
                trace("unexpected line");
            }
            catch (line:ReferenceError)
            {
                trace("line rejected", line.errorID);
            }
        }
    }
}
