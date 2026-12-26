// Copyright (c) 2026 bhgv
// EN: Query the class dynamically with SWF 9 admission.
// RU: Динамически проверить класс при допуске SWF 9.
package
{
    import flash.display.MovieClip;
    import flash.text.FontType;


    // EN: This movie has no CFF tag. RU: В этом SWF нет тега CFF.
    public final class Font4GateMovie extends MovieClip
    {


        // EN: A legacy constant remains readable while EMBEDDED_CFF is absent.
        // RU: Прежняя константа читается, а EMBEDDED_CFF отсутствует.
        public function Font4GateMovie()
        {
            super();
            var options:Object = FontType;
            trace("legacy", options.EMBEDDED, "EMBEDDED_CFF" in options);
            try
            {
                trace(options["EMBEDDED_CFF"]);
            }
            catch (error:ReferenceError)
            {
                trace("absent", error.errorID);
            }
        }
    }
}
