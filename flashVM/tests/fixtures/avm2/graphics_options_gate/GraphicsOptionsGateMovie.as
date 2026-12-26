/* Copyright (c) 2026 bhgv
 * EN: Probe new native names dynamically in a SWF 9 without static imports.
 * RU: Динамически проверить новые нативные имена SWF 9 без статического импорта.
 */
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;

    public class GraphicsOptionsGateMovie extends MovieClip
    {
        public function GraphicsOptionsGateMovie()
        {
            super();
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            trace("graphics", domain.hasDefinition("flash.display.GraphicsPathCommand"),
                domain.hasDefinition("flash.display.GraphicsPathWinding"),
                domain.hasDefinition("flash.display.TriangleCulling"));
            trace("geometry", domain.hasDefinition("flash.geom.Vector3D"),
                domain.hasDefinition("flash.geom.Matrix3D"));
            try
            {
                getDefinitionByName("flash.display::GraphicsPathCommand");
            }
            catch (e:ReferenceError)
            {
                trace("missing", e.errorID);
            }
            trace("old class", domain.hasDefinition("flash.display.MovieClip"));
        }
    }
}
