/* Copyright (c) 2026 bhgv
 * EN: The SWF 9 verifier must reject a direct new class token.
 * RU: Верификатор SWF 9 должен отклонить прямой новый токен класса.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.GraphicsPathCommand;

    public class GraphicsOptionsStaticGateMovie extends MovieClip
    {
        public function GraphicsOptionsStaticGateMovie()
        {
            super();
            var command:Object = GraphicsPathCommand;
            trace(command.NO_OP);
        }
    }
}
